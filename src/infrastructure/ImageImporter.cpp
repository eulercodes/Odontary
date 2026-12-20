#include "infrastructure/ImageImporter.h"

#include "infrastructure/DicomReader.h"
#include "infrastructure/Hashing.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QSqlError>
#include <QSqlQuery>

#include <cmath>

namespace odontary::infra
{

using namespace odontary::domain;

namespace
{

constexpr int kMinLongSide = 1000;
constexpr int kAnalysisSide = 512;

ImportResult failure(const QString& source, const QString& message)
{
    ImportResult r;
    r.status = ImportResult::Status::Failed;
    r.source = source;
    r.message = message;
    return r;
}

QString detectFormat(const QString& path, QString* extension)
{
    QFile f(path);
    if (f.open(QIODevice::ReadOnly) && f.size() >= 132 && f.seek(128) && f.read(4) == QByteArrayLiteral("DICM")) {
        *extension = QStringLiteral("dcm");
        return QStringLiteral("DICOM");
    }
    const QString ext = QFileInfo(path).suffix().toLower();
    if (ext == QLatin1String("png")) {
        *extension = ext;
        return QStringLiteral("PNG");
    }
    if (ext == QLatin1String("jpg") || ext == QLatin1String("jpeg")) {
        *extension = ext;
        return QStringLiteral("JPEG");
    }
    if (ext == QLatin1String("tif") || ext == QLatin1String("tiff")) {
        *extension = ext;
        return QStringLiteral("TIFF");
    }
    if (ext == QLatin1String("dcm") || ext == QLatin1String("dicom")) {
        *extension = QStringLiteral("dcm");
        return QStringLiteral("DICOM");
    }
    return {};
}

bool existingImageId(const QSqlDatabase& db, const QString& sha, qint64* id)
{
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT id FROM images WHERE sha256 = ?"));
    q.addBindValue(sha);
    if (q.exec() && q.next()) {
        *id = q.value(0).toLongLong();
        return true;
    }
    return false;
}

} // namespace

ImageImporter::ImageImporter(Database& database, QString projectRoot) : m_db(database), m_root(std::move(projectRoot)) {}

QStringList ImageImporter::supportedExtensions()
{
    return {QStringLiteral("png"), QStringLiteral("jpg"),  QStringLiteral("jpeg"),
            QStringLiteral("tif"), QStringLiteral("tiff"), QStringLiteral("dcm")};
}

QualityStatus ImageImporter::assessQuality(const QImage& image)
{
    if (image.isNull())
        return QualityStatus::Unknown;
    QImage g = image.convertToFormat(QImage::Format_Grayscale8);
    if (g.width() > kAnalysisSide || g.height() > kAnalysisSide)
        g = g.scaled(kAnalysisSide, kAnalysisSide, Qt::KeepAspectRatio, Qt::FastTransformation);
    double sum = 0.0;
    double sum2 = 0.0;
    for (int y = 0; y < g.height(); ++y) {
        const uchar* line = g.constScanLine(y);
        for (int x = 0; x < g.width(); ++x) {
            sum += line[x];
            sum2 += static_cast<double>(line[x]) * line[x];
        }
    }
    const double n = static_cast<double>(g.width()) * g.height();
    const double mean = sum / n;
    const double sd = std::sqrt(std::max(0.0, sum2 / n - mean * mean));
    if (mean < 25.0)
        return QualityStatus::TooDark;
    if (mean > 230.0)
        return QualityStatus::TooBright;
    if (sd < 20.0)
        return QualityStatus::LowContrast;
    if (std::max(image.width(), image.height()) < kMinLongSide)
        return QualityStatus::LowResolution;
    return QualityStatus::Ok;
}

ImportResult ImageImporter::importFile(const QString& path, const QString& actor)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile())
        return failure(path, QStringLiteral("File not found"));
    if (!info.isReadable())
        return failure(path, QStringLiteral("File is not readable"));

    QString ext;
    const QString format = detectFormat(path, &ext);
    if (format.isEmpty())
        return failure(path, QStringLiteral("Unsupported file type (supported: DICOM, PNG, JPEG, TIFF)"));

    QString err;
    const QString sha = sha256OfFile(path, &err);
    if (sha.isEmpty())
        return failure(path, QStringLiteral("Cannot hash file: %1").arg(err));

    const QSqlDatabase db = m_db.handle();
    qint64 existing = 0;
    if (existingImageId(db, sha, &existing)) {
        ImportResult r;
        r.status = ImportResult::Status::Duplicate;
        r.source = path;
        r.imageId = existing;
        r.message = QStringLiteral("Identical content already imported as image #%1").arg(existing);
        return r;
    }

    QImage pixels;
    bool dicomIdentifiers = false;
    QString derivedRelative;
    if (format == QLatin1String("DICOM")) {
        DicomInfo dicom;
        if (!readDicom(path, &dicom, &err))
            return failure(path, err);
        pixels = dicom.display;
        dicomIdentifiers = !dicom.identifyingTagsPresent.isEmpty();
    } else {
        QImageReader reader(path);
        reader.setAutoTransform(false);
        pixels = reader.read();
        if (pixels.isNull())
            return failure(path, QStringLiteral("Image cannot be decoded: %1").arg(reader.errorString()));
    }
    if (pixels.width() <= 0 || pixels.height() <= 0)
        return failure(path, QStringLiteral("Image has invalid dimensions"));

    const QString shard = sha.left(2);
    const QString originalRelative = QStringLiteral("images/original/%1/%2.%3").arg(shard, sha, ext);
    const QString originalAbsolute = QDir(m_root).filePath(originalRelative);
    QDir().mkpath(QFileInfo(originalAbsolute).absolutePath());

    QStringList createdFiles;
    auto cleanup = [&createdFiles]() {
        for (const QString& f : createdFiles)
            QFile::remove(f);
    };

    if (!QFile::exists(originalAbsolute)) {
        if (!QFile::copy(path, originalAbsolute))
            return failure(path, QStringLiteral("Cannot copy image into project storage"));
        createdFiles << originalAbsolute;
    }
    if (sha256OfFile(originalAbsolute) != sha) {
        cleanup();
        return failure(path, QStringLiteral("Stored copy failed integrity verification"));
    }

    QString displayRelative = originalRelative;
    if (format == QLatin1String("DICOM")) {
        displayRelative = QStringLiteral("images/derived/%1.png").arg(sha);
        const QString derivedAbsolute = QDir(m_root).filePath(displayRelative);
        QDir().mkpath(QFileInfo(derivedAbsolute).absolutePath());
        if (!pixels.save(derivedAbsolute, "PNG")) {
            cleanup();
            return failure(path, QStringLiteral("Cannot write display derivative"));
        }
        createdFiles << derivedAbsolute;
    }

    const QualityStatus quality = assessQuality(pixels);
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    QSqlDatabase mutableDb = m_db.handle();
    if (!mutableDb.transaction()) {
        cleanup();
        return failure(path, mutableDb.lastError().text());
    }
    QSqlQuery q(mutableDb);
    q.prepare(QStringLiteral("INSERT INTO images (sha256, original_name, format, original_path, display_path, width, height, "
                             "size_bytes, quality, dicom_identifiers_present, burned_in_text_reviewed, imported_at) "
                             "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 0, ?)"));
    q.addBindValue(sha);
    q.addBindValue(info.fileName());
    q.addBindValue(format);
    q.addBindValue(originalRelative);
    q.addBindValue(displayRelative);
    q.addBindValue(pixels.width());
    q.addBindValue(pixels.height());
    q.addBindValue(info.size());
    q.addBindValue(toString(quality));
    q.addBindValue(dicomIdentifiers ? 1 : 0);
    q.addBindValue(now);
    bool ok = q.exec();
    const qint64 newId = ok ? q.lastInsertId().toLongLong() : 0;
    if (ok) {
        QSqlQuery audit(mutableDb);
        audit.prepare(QStringLiteral(
            "INSERT INTO audit_log (at, actor, action, entity, entity_id, detail) VALUES (?, ?, 'import', 'image', ?, ?)"));
        audit.addBindValue(now);
        audit.addBindValue(actor);
        audit.addBindValue(newId);
        audit.addBindValue(format);
        ok = audit.exec();
        if (!ok)
            err = audit.lastError().text();
    } else {
        err = q.lastError().text();
    }
    if (!ok) {
        mutableDb.rollback();
        cleanup();
        return failure(path, QStringLiteral("Database error: %1").arg(err));
    }
    if (!mutableDb.commit()) {
        cleanup();
        return failure(path, mutableDb.lastError().text());
    }

    ImportResult r;
    r.status = ImportResult::Status::Imported;
    r.source = path;
    r.imageId = newId;
    r.message = QStringLiteral("Imported as image #%1").arg(newId);
    return r;
}

} // namespace odontary::infra
