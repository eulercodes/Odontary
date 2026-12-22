#include "application/ProjectService.h"

#include "infrastructure/ImageImporter.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>

#include <algorithm>

namespace odontary::app
{

using namespace odontary::domain;

namespace
{

const QString kLocalActor = QStringLiteral("local-user");

void setError(QString* target, const QString& text)
{
    if (target)
        *target = text;
}

QString sanitiseName(const QString& name)
{
    QString out = name.trimmed();
    out.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|\\x00-\\x1f]")), QStringLiteral("_"));
    while (out.startsWith(QLatin1Char('.')))
        out.remove(0, 1);
    return out;
}

ImageRecord recordFrom(const QSqlQuery& q)
{
    ImageRecord r;
    r.id = q.value(0).toLongLong();
    r.sha256 = q.value(1).toString();
    r.originalName = q.value(2).toString();
    r.format = q.value(3).toString();
    r.originalPath = q.value(4).toString();
    r.displayPath = q.value(5).toString();
    r.width = q.value(6).toInt();
    r.height = q.value(7).toInt();
    r.sizeBytes = q.value(8).toLongLong();
    r.quality = qualityFromString(q.value(9).toString());
    r.importedAtUtc = q.value(10).toString();
    r.dicomIdentifiersPresent = q.value(11).toBool();
    r.burnedInTextReviewed = q.value(12).toBool();
    return r;
}

const char* kImageColumns = "id, sha256, original_name, format, original_path, display_path, width, height, size_bytes, quality, "
                            "imported_at, dicom_identifiers_present, burned_in_text_reviewed";

} // namespace

QString ProjectService::localActor()
{
    return kLocalActor;
}

QString ProjectService::projectDatabaseFileName()
{
    return QStringLiteral("project.db");
}

bool ProjectService::isOpen() const
{
    return m_db.isOpen();
}

QString ProjectService::absolutePath(const QString& relativePath) const
{
    return QDir(m_root).filePath(relativePath);
}

bool ProjectService::initialiseLayout(QString* error)
{
    for (const char* sub : {"images/original", "images/derived", "backups"}) {
        if (!QDir().mkpath(QDir(m_root).filePath(QLatin1String(sub)))) {
            setError(error, QStringLiteral("Cannot create project directory %1").arg(QLatin1String(sub)));
            return false;
        }
    }
    return true;
}

bool ProjectService::create(const QString& parentDirectory, const QString& name, QString* error)
{
    close();
    const QString clean = sanitiseName(name);
    if (clean.isEmpty()) {
        setError(error, QStringLiteral("Project name must not be empty"));
        return false;
    }
    if (!QFileInfo(parentDirectory).isDir()) {
        setError(error, QStringLiteral("Parent directory does not exist"));
        return false;
    }
    const QString root = QDir(parentDirectory).filePath(clean + QStringLiteral(".odontary"));
    if (QFileInfo::exists(root)) {
        setError(error, QStringLiteral("A project folder with this name already exists; refusing to overwrite it"));
        return false;
    }
    if (!QDir().mkpath(root)) {
        setError(error, QStringLiteral("Cannot create project folder"));
        return false;
    }
    m_root = QDir(root).absolutePath();
    if (!initialiseLayout(error) || !m_db.open(QDir(m_root).filePath(projectDatabaseFileName()), error)) {
        m_db.close();
        QDir(m_root).removeRecursively();
        m_root.clear();
        return false;
    }

    QSqlDatabase db = m_db.handle();
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    bool ok = db.transaction();
    QSqlQuery q(db);
    const QList<QPair<QString, QString>> meta = {
        {QStringLiteral("name"), clean},
        {QStringLiteral("created_at"), now},
        {QStringLiteral("created_with"), QStringLiteral("Odontary")},
    };
    for (const auto& kv : meta) {
        q.prepare(QStringLiteral("INSERT INTO project_meta (key, value) VALUES (?, ?)"));
        q.addBindValue(kv.first);
        q.addBindValue(kv.second);
        ok = ok && q.exec();
    }
    q.prepare(QStringLiteral("INSERT INTO audit_log (at, actor, action, entity, entity_id, detail) "
                             "VALUES (?, ?, 'create', 'project', NULL, NULL)"));
    q.addBindValue(now);
    q.addBindValue(kLocalActor);
    ok = ok && q.exec();
    if (ok)
        ok = db.commit();
    else
        db.rollback();
    if (!ok) {
        setError(error, QStringLiteral("Cannot initialise project metadata"));
        q.finish();
        m_db.close();
        QDir(m_root).removeRecursively();
        m_root.clear();
        return false;
    }
    m_name = clean;
    return true;
}

bool ProjectService::open(const QString& projectDirectory, QString* error)
{
    close();
    QString dir = projectDirectory;
    if (QFileInfo(dir).isFile() && QFileInfo(dir).fileName() == projectDatabaseFileName())
        dir = QFileInfo(dir).absolutePath();
    const QString dbFile = QDir(dir).filePath(projectDatabaseFileName());
    if (!QFileInfo::exists(dbFile)) {
        setError(error, QStringLiteral("Not an Odontary project: %1 not found").arg(projectDatabaseFileName()));
        return false;
    }
    m_root = QDir(dir).absolutePath();
    if (!m_db.open(dbFile, error)) {
        m_root.clear();
        return false;
    }
    if (!initialiseLayout(error)) {
        m_db.close();
        m_root.clear();
        return false;
    }
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT value FROM project_meta WHERE key = 'name'"));
    m_name = (q.exec() && q.next()) ? q.value(0).toString() : QFileInfo(m_root).completeBaseName();
    return true;
}

void ProjectService::close()
{
    m_db.close();
    m_root.clear();
    m_name.clear();
}

QStringList ProjectService::expandPaths(const QStringList& paths)
{
    QStringList files;
    const QStringList extensions = infra::ImageImporter::supportedExtensions();
    QStringList filters;
    for (const QString& e : extensions)
        filters << QStringLiteral("*.") + e;
    for (const QString& p : paths) {
        const QFileInfo fi(p);
        if (fi.isDir()) {
            QStringList found;
            QDirIterator it(p, filters, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
            while (it.hasNext())
                found << it.next();
            std::sort(found.begin(), found.end());
            files += found;
        } else {
            files << p;
        }
    }
    return files;
}

QVector<ImportResult> ProjectService::importPaths(const QStringList& paths, const ProgressCallback& progress)
{
    QVector<ImportResult> results;
    if (!isOpen())
        return results;
    const QStringList files = expandPaths(paths);
    infra::ImageImporter importer(m_db, m_root);
    int done = 0;
    for (const QString& f : files) {
        if (progress && !progress(done, static_cast<int>(files.size())))
            break;
        results.push_back(importer.importFile(f, kLocalActor));
        ++done;
    }
    if (progress)
        progress(done, static_cast<int>(files.size()));
    return results;
}

QVector<ImageRecord> ProjectService::listImages(QString* error) const
{
    QVector<ImageRecord> out;
    if (!isOpen())
        return out;
    QSqlQuery q(m_db.handle());
    if (!q.exec(QStringLiteral("SELECT %1 FROM images ORDER BY id").arg(QLatin1String(kImageColumns)))) {
        setError(error, q.lastError().text());
        return out;
    }
    while (q.next())
        out.push_back(recordFrom(q));
    return out;
}

std::optional<ImageRecord> ProjectService::image(qint64 id) const
{
    if (!isOpen())
        return std::nullopt;
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT %1 FROM images WHERE id = ?").arg(QLatin1String(kImageColumns)));
    q.addBindValue(id);
    if (q.exec() && q.next())
        return recordFrom(q);
    return std::nullopt;
}

int ProjectService::imageCount() const
{
    if (!isOpen())
        return 0;
    QSqlQuery q(m_db.handle());
    return (q.exec(QStringLiteral("SELECT COUNT(*) FROM images")) && q.next()) ? q.value(0).toInt() : 0;
}

bool ProjectService::backup(QString* backupFile, QString* error)
{
    if (!isOpen()) {
        setError(error, QStringLiteral("No project is open"));
        return false;
    }
    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    const QString target = absolutePath(QStringLiteral("backups/project-%1.db").arg(stamp));
    if (!m_db.backupTo(target, error))
        return false;
    if (backupFile)
        *backupFile = target;
    return true;
}

bool ProjectService::restoreBackup(const QString& backupFile, QString* error)
{
    if (!isOpen()) {
        setError(error, QStringLiteral("No project is open"));
        return false;
    }
    if (!QFileInfo::exists(backupFile)) {
        setError(error, QStringLiteral("Backup file not found"));
        return false;
    }
    {
        infra::Database probe;
        const QString probeCopy = absolutePath(QStringLiteral("backups/.verify.tmp"));
        QFile::remove(probeCopy);
        if (!QFile::copy(backupFile, probeCopy)) {
            setError(error, QStringLiteral("Cannot read backup file"));
            return false;
        }
        const bool valid = probe.open(probeCopy, error);
        probe.close();
        QFile::remove(probeCopy);
        if (!valid)
            return false;
    }
    const QString root = m_root;
    const QString dbFile = QDir(root).filePath(projectDatabaseFileName());
    const QString safety =
        QDir(root).filePath(QStringLiteral("backups/pre-restore-%1.db")
                                .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"))));
    close();
    if (!QFile::rename(dbFile, safety)) {
        setError(error, QStringLiteral("Cannot set aside the current project database"));
        open(root, nullptr);
        return false;
    }
    if (!QFile::copy(backupFile, dbFile)) {
        QFile::rename(safety, dbFile);
        setError(error, QStringLiteral("Cannot copy backup into place; the original database was kept"));
        open(root, nullptr);
        return false;
    }
    return open(root, error);
}

} // namespace odontary::app
