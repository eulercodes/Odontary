#include "infrastructure/AnnotationRepository.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>

namespace odontary::infra
{

using namespace odontary::domain;

namespace
{

const char* kColumns =
    "id, image_id, category, tooth_fdi, quadrant, status, geometry_kind, geometry_json, confidence, notes, annotator, "
    "image_width, image_height, created_at, modified_at, revision, deleted";

void setError(QString* target, const QString& text)
{
    if (target)
        *target = text;
}

QString nowUtc()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

QVariant optionalInt(const std::optional<int>& v)
{
    return v ? QVariant(*v) : QVariant(QMetaType(QMetaType::Int));
}

Annotation readAnnotation(const QSqlQuery& q)
{
    Annotation a;
    a.id = q.value(0).toLongLong();
    a.imageId = q.value(1).toLongLong();
    a.category = categoryFromString(q.value(2).toString()).value_or(DiseaseCategory::Caries);
    if (!q.value(3).isNull())
        a.toothFdi = q.value(3).toInt();
    if (!q.value(4).isNull())
        a.quadrant = q.value(4).toInt();
    a.status = findingStatusFromString(q.value(5).toString()).value_or(FindingStatus::Uncertain);
    if (!q.value(6).isNull()) {
        const QJsonObject json = QJsonDocument::fromJson(q.value(7).toString().toUtf8()).object();
        a.geometry = geometryFromJson(q.value(6).toString(), json, nullptr);
    }
    a.confidence = confidenceFromString(q.value(8).toString()).value_or(Confidence::Unspecified);
    a.notes = q.value(9).toString();
    a.annotator = q.value(10).toString();
    a.imageWidth = q.value(11).toInt();
    a.imageHeight = q.value(12).toInt();
    a.createdAt = q.value(13).toString();
    a.modifiedAt = q.value(14).toString();
    a.revision = q.value(15).toInt();
    a.deleted = q.value(16).toBool();
    return a;
}

QByteArray snapshotJson(const Annotation& a)
{
    QJsonObject o{{QStringLiteral("id"), a.id},
                  {QStringLiteral("image_id"), a.imageId},
                  {QStringLiteral("category"), toString(a.category)},
                  {QStringLiteral("status"), toString(a.status)},
                  {QStringLiteral("confidence"), toString(a.confidence)},
                  {QStringLiteral("notes"), a.notes},
                  {QStringLiteral("annotator"), a.annotator},
                  {QStringLiteral("image_width"), a.imageWidth},
                  {QStringLiteral("image_height"), a.imageHeight},
                  {QStringLiteral("created_at"), a.createdAt},
                  {QStringLiteral("modified_at"), a.modifiedAt},
                  {QStringLiteral("revision"), a.revision},
                  {QStringLiteral("deleted"), a.deleted}};
    if (a.toothFdi)
        o.insert(QStringLiteral("tooth_fdi"), *a.toothFdi);
    if (a.quadrant)
        o.insert(QStringLiteral("quadrant"), *a.quadrant);
    if (a.geometry) {
        o.insert(QStringLiteral("geometry_kind"), geometryKind(*a.geometry));
        o.insert(QStringLiteral("geometry"), geometryToJson(*a.geometry));
    }
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

Annotation annotationFromSnapshot(const QByteArray& bytes)
{
    const QJsonObject o = QJsonDocument::fromJson(bytes).object();
    Annotation a;
    a.id = static_cast<qint64>(o.value(QStringLiteral("id")).toDouble());
    a.imageId = static_cast<qint64>(o.value(QStringLiteral("image_id")).toDouble());
    a.category = categoryFromString(o.value(QStringLiteral("category")).toString()).value_or(DiseaseCategory::Caries);
    a.status = findingStatusFromString(o.value(QStringLiteral("status")).toString()).value_or(FindingStatus::Uncertain);
    a.confidence = confidenceFromString(o.value(QStringLiteral("confidence")).toString()).value_or(Confidence::Unspecified);
    a.notes = o.value(QStringLiteral("notes")).toString();
    a.annotator = o.value(QStringLiteral("annotator")).toString();
    a.imageWidth = o.value(QStringLiteral("image_width")).toInt();
    a.imageHeight = o.value(QStringLiteral("image_height")).toInt();
    a.createdAt = o.value(QStringLiteral("created_at")).toString();
    a.modifiedAt = o.value(QStringLiteral("modified_at")).toString();
    a.revision = o.value(QStringLiteral("revision")).toInt();
    a.deleted = o.value(QStringLiteral("deleted")).toBool();
    if (o.contains(QStringLiteral("tooth_fdi")))
        a.toothFdi = o.value(QStringLiteral("tooth_fdi")).toInt();
    if (o.contains(QStringLiteral("quadrant")))
        a.quadrant = o.value(QStringLiteral("quadrant")).toInt();
    if (o.contains(QStringLiteral("geometry_kind")))
        a.geometry = geometryFromJson(o.value(QStringLiteral("geometry_kind")).toString(),
                                      o.value(QStringLiteral("geometry")).toObject(), nullptr);
    return a;
}

} // namespace

AnnotationRepository::AnnotationRepository(Database& database) : m_db(database) {}

bool AnnotationRepository::audit(const QString& actor, const QString& action, qint64 entityId, const QString& entity,
                                 QString* error)
{
    QSqlQuery q(m_db.handle());
    q.prepare(
        QStringLiteral("INSERT INTO audit_log (at, actor, action, entity, entity_id, detail) VALUES (?, ?, ?, ?, ?, NULL)"));
    q.addBindValue(nowUtc());
    q.addBindValue(actor);
    q.addBindValue(action);
    q.addBindValue(entity);
    q.addBindValue(entityId);
    if (!q.exec()) {
        setError(error, q.lastError().text());
        return false;
    }
    return true;
}

bool AnnotationRepository::writeRevision(qint64 id, const QString& changeType, const QString& actor, QString* error)
{
    const auto current = get(id);
    if (!current) {
        setError(error, QStringLiteral("Annotation vanished while recording its revision"));
        return false;
    }
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral(
        "INSERT INTO annotation_revisions (annotation_id, revision, change_type, snapshot_json, changed_at, changed_by) "
        "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(id);
    q.addBindValue(current->revision);
    q.addBindValue(changeType);
    q.addBindValue(QString::fromUtf8(snapshotJson(*current)));
    q.addBindValue(nowUtc());
    q.addBindValue(actor);
    if (!q.exec()) {
        setError(error, q.lastError().text());
        return false;
    }
    return audit(actor, changeType, id, QStringLiteral("annotation"), error);
}

std::optional<qint64> AnnotationRepository::create(const Annotation& input, QString* error)
{
    Annotation a = normalized(input);
    const QStringList problems = validate(a);
    if (!problems.isEmpty()) {
        setError(error, problems.join(QStringLiteral("; ")));
        return std::nullopt;
    }
    QSqlDatabase db = m_db.handle();
    QSqlQuery dims(db);
    dims.prepare(QStringLiteral("SELECT width, height FROM images WHERE id = ?"));
    dims.addBindValue(a.imageId);
    if (!dims.exec() || !dims.next()) {
        setError(error, QStringLiteral("Image %1 does not exist").arg(a.imageId));
        return std::nullopt;
    }
    a.imageWidth = dims.value(0).toInt();
    a.imageHeight = dims.value(1).toInt();
    dims.finish();

    const QString now = nowUtc();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return std::nullopt;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "INSERT INTO annotations (image_id, category, tooth_fdi, quadrant, status, geometry_kind, geometry_json, confidence, "
        "notes, annotator, image_width, image_height, created_at, modified_at, revision, deleted) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1, 0)"));
    q.addBindValue(a.imageId);
    q.addBindValue(toString(a.category));
    q.addBindValue(optionalInt(a.toothFdi));
    q.addBindValue(optionalInt(a.quadrant));
    q.addBindValue(toString(a.status));
    if (a.geometry) {
        q.addBindValue(geometryKind(*a.geometry));
        q.addBindValue(QString::fromUtf8(QJsonDocument(geometryToJson(*a.geometry)).toJson(QJsonDocument::Compact)));
    } else {
        q.addBindValue(QVariant(QMetaType(QMetaType::QString)));
        q.addBindValue(QVariant(QMetaType(QMetaType::QString)));
    }
    q.addBindValue(toString(a.confidence));
    q.addBindValue(a.notes);
    q.addBindValue(a.annotator);
    q.addBindValue(a.imageWidth);
    q.addBindValue(a.imageHeight);
    q.addBindValue(now);
    q.addBindValue(now);
    QString err;
    bool ok = q.exec();
    const qint64 id = ok ? q.lastInsertId().toLongLong() : 0;
    if (!ok)
        err = q.lastError().text();
    q.finish();
    if (ok)
        ok = writeRevision(id, QStringLiteral("create"), a.annotator, &err);
    if (!ok) {
        db.rollback();
        setError(error, err);
        return std::nullopt;
    }
    if (!db.commit()) {
        setError(error, db.lastError().text());
        return std::nullopt;
    }
    return id;
}

bool AnnotationRepository::update(const Annotation& input, int expectedRevision, const QString& actor, QString* error)
{
    const auto current = get(input.id);
    if (!current || current->deleted) {
        setError(error, QStringLiteral("Annotation %1 does not exist").arg(input.id));
        return false;
    }
    if (current->revision != expectedRevision) {
        setError(error, QStringLiteral("Annotation was modified elsewhere (stored revision %1, expected %2)")
                            .arg(current->revision)
                            .arg(expectedRevision));
        return false;
    }
    Annotation merged = *current;
    merged.category = input.category;
    merged.toothFdi = input.toothFdi;
    merged.quadrant = input.toothFdi ? std::nullopt : input.quadrant;
    merged.status = input.status;
    merged.geometry = input.geometry;
    merged.confidence = input.confidence;
    merged.notes = input.notes;
    merged = normalized(merged);
    const QStringList problems = validate(merged);
    if (!problems.isEmpty()) {
        setError(error, problems.join(QStringLiteral("; ")));
        return false;
    }
    return restore(merged, expectedRevision, actor, error);
}

bool AnnotationRepository::restore(const Annotation& stateInput, int expectedRevision, const QString& actor, QString* error)
{
    const auto current = get(stateInput.id);
    if (!current) {
        setError(error, QStringLiteral("Annotation %1 does not exist").arg(stateInput.id));
        return false;
    }
    if (current->revision != expectedRevision) {
        setError(error, QStringLiteral("Annotation was modified elsewhere (stored revision %1, expected %2)")
                            .arg(current->revision)
                            .arg(expectedRevision));
        return false;
    }
    Annotation a = *current;
    a.category = stateInput.category;
    a.toothFdi = stateInput.toothFdi;
    a.quadrant = stateInput.toothFdi ? std::nullopt : stateInput.quadrant;
    a.status = stateInput.status;
    a.geometry = stateInput.geometry;
    a.confidence = stateInput.confidence;
    a.notes = stateInput.notes;
    a = normalized(a);
    const QStringList problems = validate(a);
    if (!problems.isEmpty()) {
        setError(error, problems.join(QStringLiteral("; ")));
        return false;
    }
    const QString change = current->deleted ? QStringLiteral("restore") : QStringLiteral("update");

    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "UPDATE annotations SET category = ?, tooth_fdi = ?, quadrant = ?, status = ?, geometry_kind = ?, geometry_json = ?, "
        "confidence = ?, notes = ?, modified_at = ?, revision = revision + 1, deleted = 0 WHERE id = ? AND revision = ?"));
    q.addBindValue(toString(a.category));
    q.addBindValue(optionalInt(a.toothFdi));
    q.addBindValue(optionalInt(a.quadrant));
    q.addBindValue(toString(a.status));
    if (a.geometry) {
        q.addBindValue(geometryKind(*a.geometry));
        q.addBindValue(QString::fromUtf8(QJsonDocument(geometryToJson(*a.geometry)).toJson(QJsonDocument::Compact)));
    } else {
        q.addBindValue(QVariant(QMetaType(QMetaType::QString)));
        q.addBindValue(QVariant(QMetaType(QMetaType::QString)));
    }
    q.addBindValue(toString(a.confidence));
    q.addBindValue(a.notes);
    q.addBindValue(nowUtc());
    q.addBindValue(a.id);
    q.addBindValue(expectedRevision);
    QString err;
    bool ok = q.exec() && q.numRowsAffected() == 1;
    if (!ok)
        err = q.lastError().isValid() ? q.lastError().text() : QStringLiteral("Annotation was modified concurrently");
    q.finish();
    if (ok)
        ok = writeRevision(a.id, change, actor, &err);
    if (!ok) {
        db.rollback();
        setError(error, err);
        return false;
    }
    if (!db.commit()) {
        setError(error, db.lastError().text());
        return false;
    }
    return true;
}

bool AnnotationRepository::remove(qint64 id, int expectedRevision, const QString& actor, QString* error)
{
    const auto current = get(id);
    if (!current || current->deleted) {
        setError(error, QStringLiteral("Annotation %1 does not exist").arg(id));
        return false;
    }
    if (current->revision != expectedRevision) {
        setError(error, QStringLiteral("Annotation was modified elsewhere (stored revision %1, expected %2)")
                            .arg(current->revision)
                            .arg(expectedRevision));
        return false;
    }
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "UPDATE annotations SET deleted = 1, modified_at = ?, revision = revision + 1 WHERE id = ? AND revision = ?"));
    q.addBindValue(nowUtc());
    q.addBindValue(id);
    q.addBindValue(expectedRevision);
    QString err;
    bool ok = q.exec() && q.numRowsAffected() == 1;
    if (!ok)
        err = q.lastError().isValid() ? q.lastError().text() : QStringLiteral("Annotation was modified concurrently");
    q.finish();
    if (ok)
        ok = writeRevision(id, QStringLiteral("delete"), actor, &err);
    if (!ok) {
        db.rollback();
        setError(error, err);
        return false;
    }
    if (!db.commit()) {
        setError(error, db.lastError().text());
        return false;
    }
    return true;
}

std::optional<Annotation> AnnotationRepository::get(qint64 id) const
{
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT %1 FROM annotations WHERE id = ?").arg(QLatin1String(kColumns)));
    q.addBindValue(id);
    if (q.exec() && q.next())
        return readAnnotation(q);
    return std::nullopt;
}

QVector<Annotation> AnnotationRepository::forImage(qint64 imageId, std::optional<int> toothFdi) const
{
    QVector<Annotation> out;
    QString sql = QStringLiteral("SELECT %1 FROM annotations WHERE image_id = ? AND deleted = 0").arg(QLatin1String(kColumns));
    if (toothFdi)
        sql += QStringLiteral(" AND tooth_fdi = ?");
    sql += QStringLiteral(" ORDER BY id");
    QSqlQuery q(m_db.handle());
    q.prepare(sql);
    q.addBindValue(imageId);
    if (toothFdi)
        q.addBindValue(*toothFdi);
    if (q.exec())
        while (q.next())
            out.push_back(readAnnotation(q));
    return out;
}

QVector<AnnotationRevision> AnnotationRepository::history(qint64 id) const
{
    QVector<AnnotationRevision> out;
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT revision, change_type, changed_at, changed_by, snapshot_json FROM annotation_revisions "
                             "WHERE annotation_id = ? ORDER BY revision"));
    q.addBindValue(id);
    if (q.exec()) {
        while (q.next()) {
            AnnotationRevision r;
            r.revision = q.value(0).toInt();
            r.changeType = q.value(1).toString();
            r.changedAt = q.value(2).toString();
            r.changedBy = q.value(3).toString();
            r.snapshot = annotationFromSnapshot(q.value(4).toString().toUtf8());
            out.push_back(r);
        }
    }
    return out;
}

bool AnnotationRepository::setToothStatus(qint64 imageId, int toothFdi, ToothStatus status, const QString& actor, QString* error)
{
    if (!fdi::isValid(toothFdi)) {
        setError(error, QStringLiteral("Invalid FDI tooth number %1").arg(toothFdi));
        return false;
    }
    if (actor.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Actor must not be empty"));
        return false;
    }
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }
    QSqlQuery q(db);
    q.prepare(
        QStringLiteral("INSERT INTO tooth_status (image_id, tooth_fdi, status, modified_by, modified_at) VALUES (?, ?, ?, ?, ?) "
                       "ON CONFLICT(image_id, tooth_fdi) DO UPDATE SET status = excluded.status, "
                       "modified_by = excluded.modified_by, modified_at = excluded.modified_at"));
    q.addBindValue(imageId);
    q.addBindValue(toothFdi);
    q.addBindValue(toString(status));
    q.addBindValue(actor);
    q.addBindValue(nowUtc());
    QString err;
    bool ok = q.exec();
    if (!ok)
        err = q.lastError().text();
    q.finish();
    if (ok)
        ok = audit(actor, QStringLiteral("tooth_status"), imageId, QStringLiteral("image"), &err);
    if (!ok) {
        db.rollback();
        setError(error, err);
        return false;
    }
    if (!db.commit()) {
        setError(error, db.lastError().text());
        return false;
    }
    return true;
}

QMap<int, ToothStatus> AnnotationRepository::toothStatuses(qint64 imageId) const
{
    QMap<int, ToothStatus> out;
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT tooth_fdi, status FROM tooth_status WHERE image_id = ?"));
    q.addBindValue(imageId);
    if (q.exec())
        while (q.next())
            out.insert(q.value(0).toInt(), toothStatusFromString(q.value(1).toString()).value_or(ToothStatus::Uncertain));
    return out;
}

} // namespace odontary::infra
