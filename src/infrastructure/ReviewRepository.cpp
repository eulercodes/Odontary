#include "infrastructure/ReviewRepository.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>

namespace odontary::infra
{

using namespace odontary::domain;

namespace
{

void setError(QString* target, const QString& text)
{
    if (target)
        *target = text;
}

QString nowUtc()
{
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
}

User readUser(const QSqlQuery& q)
{
    User u;
    u.id = q.value(0).toLongLong();
    u.username = q.value(1).toString();
    u.displayName = q.value(2).toString();
    u.role = roleFromString(q.value(3).toString()).value_or(Role::Annotator);
    u.createdAt = q.value(4).toString();
    return u;
}

ImageWorkflow readWorkflow(const QSqlQuery& q)
{
    ImageWorkflow w;
    w.imageId = q.value(0).toLongLong();
    if (!q.value(1).isNull())
        w.annotatorId = q.value(1).toLongLong();
    if (!q.value(2).isNull())
        w.reviewerId = q.value(2).toLongLong();
    w.status = workflowStatusFromString(q.value(3).toString()).value_or(WorkflowStatus::Unassigned);
    w.updatedAt = q.value(4).toString();
    w.updatedBy = q.value(5).toString();
    if (!q.value(6).isNull())
        w.approvedBy = q.value(6).toLongLong();
    w.approvedAt = q.value(7).toString();
    return w;
}

QVariant optionalId(const std::optional<qint64>& v)
{
    return v ? QVariant(*v) : QVariant(QMetaType(QMetaType::LongLong));
}

const char* kWorkflowColumns = "image_id, annotator_id, reviewer_id, status, updated_at, updated_by, approved_by, approved_at";

} // namespace

ReviewRepository::ReviewRepository(Database& database) : m_db(database) {}

bool ReviewRepository::audit(const QString& actor, const QString& action, const QString& entity, qint64 entityId,
                             const QString& detail, QString* error)
{
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("INSERT INTO audit_log (at, actor, action, entity, entity_id, detail) VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(nowUtc());
    q.addBindValue(actor);
    q.addBindValue(action);
    q.addBindValue(entity);
    q.addBindValue(entityId);
    q.addBindValue(detail.isNull() ? QString::fromLatin1("") : detail);
    if (!q.exec()) {
        setError(error, q.lastError().text());
        return false;
    }
    return true;
}

std::optional<qint64> ReviewRepository::createUser(const QString& username, const QString& displayName, Role role,
                                                   const QString& actor, QString* error)
{
    if (!isValidUsername(username)) {
        setError(error, QStringLiteral("Username must be 2 to 32 characters: lowercase letters, digits, '.', '_' or '-', "
                                       "starting with a letter or digit"));
        return std::nullopt;
    }
    if (displayName.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Display name must not be empty"));
        return std::nullopt;
    }
    if (userByName(username)) {
        setError(error, QStringLiteral("User '%1' already exists").arg(username));
        return std::nullopt;
    }
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return std::nullopt;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral("INSERT INTO users (username, display_name, role, created_at) VALUES (?, ?, ?, ?)"));
    q.addBindValue(username);
    q.addBindValue(displayName.trimmed());
    q.addBindValue(toString(role));
    q.addBindValue(nowUtc());
    QString err;
    bool ok = q.exec();
    const qint64 id = ok ? q.lastInsertId().toLongLong() : 0;
    if (!ok)
        err = q.lastError().text();
    q.finish();
    if (ok)
        ok = audit(actor, QStringLiteral("create_user"), QStringLiteral("user"), id, toString(role), &err);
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

bool ReviewRepository::setUserRole(qint64 id, Role role, const QString& actor, QString* error)
{
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral("UPDATE users SET role = ? WHERE id = ?"));
    q.addBindValue(toString(role));
    q.addBindValue(id);
    QString err;
    bool ok = q.exec() && q.numRowsAffected() == 1;
    if (!ok)
        err = q.lastError().isValid() ? q.lastError().text() : QStringLiteral("User does not exist");
    q.finish();
    if (ok)
        ok = audit(actor, QStringLiteral("set_role"), QStringLiteral("user"), id, toString(role), &err);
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

std::optional<User> ReviewRepository::user(qint64 id) const
{
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT id, username, display_name, role, created_at FROM users WHERE id = ?"));
    q.addBindValue(id);
    if (q.exec() && q.next())
        return readUser(q);
    return std::nullopt;
}

std::optional<User> ReviewRepository::userByName(const QString& username) const
{
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT id, username, display_name, role, created_at FROM users WHERE username = ?"));
    q.addBindValue(username);
    if (q.exec() && q.next())
        return readUser(q);
    return std::nullopt;
}

QVector<User> ReviewRepository::users() const
{
    QVector<User> out;
    QSqlQuery q(m_db.handle());
    if (q.exec(QStringLiteral("SELECT id, username, display_name, role, created_at FROM users ORDER BY id")))
        while (q.next())
            out.push_back(readUser(q));
    return out;
}

ImageWorkflow ReviewRepository::workflow(qint64 imageId) const
{
    QSqlQuery q(m_db.handle());
    q.prepare(QStringLiteral("SELECT %1 FROM image_workflow WHERE image_id = ?").arg(QLatin1String(kWorkflowColumns)));
    q.addBindValue(imageId);
    if (q.exec() && q.next())
        return readWorkflow(q);
    ImageWorkflow w;
    w.imageId = imageId;
    return w;
}

QMap<qint64, ImageWorkflow> ReviewRepository::workflows() const
{
    QMap<qint64, ImageWorkflow> out;
    QSqlQuery q(m_db.handle());
    if (q.exec(QStringLiteral("SELECT %1 FROM image_workflow").arg(QLatin1String(kWorkflowColumns))))
        while (q.next()) {
            const ImageWorkflow w = readWorkflow(q);
            out.insert(w.imageId, w);
        }
    return out;
}

bool ReviewRepository::saveWorkflow(const ImageWorkflow& w, const QString& actor, const QString& action, const QString& detail,
                                    QString* error)
{
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "INSERT INTO image_workflow (image_id, annotator_id, reviewer_id, status, updated_at, updated_by, approved_by, "
        "approved_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(image_id) DO UPDATE SET annotator_id = excluded.annotator_id, reviewer_id = excluded.reviewer_id, "
        "status = excluded.status, updated_at = excluded.updated_at, updated_by = excluded.updated_by, "
        "approved_by = excluded.approved_by, approved_at = excluded.approved_at"));
    q.addBindValue(w.imageId);
    q.addBindValue(optionalId(w.annotatorId));
    q.addBindValue(optionalId(w.reviewerId));
    q.addBindValue(toString(w.status));
    q.addBindValue(nowUtc());
    q.addBindValue(actor);
    q.addBindValue(optionalId(w.approvedBy));
    q.addBindValue(w.approvedBy ? (w.approvedAt.isEmpty() ? nowUtc() : w.approvedAt) : QVariant(QMetaType(QMetaType::QString)));
    QString err;
    bool ok = q.exec();
    if (!ok)
        err = q.lastError().text();
    q.finish();
    if (ok)
        ok = audit(actor, action, QStringLiteral("image"), w.imageId, detail, &err);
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

std::optional<qint64> ReviewRepository::addReview(const Review& review, QString* error)
{
    QSqlDatabase db = m_db.handle();
    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return std::nullopt;
    }
    QSqlQuery q(db);
    q.prepare(QStringLiteral("INSERT INTO reviews (annotation_id, annotation_revision, decision, reviewer, comment, created_at) "
                             "VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(review.annotationId);
    q.addBindValue(review.annotationRevision);
    q.addBindValue(toString(review.decision));
    q.addBindValue(review.reviewer);
    q.addBindValue(review.comment.isNull() ? QString::fromLatin1("") : review.comment.trimmed());
    q.addBindValue(nowUtc());
    QString err;
    bool ok = q.exec();
    const qint64 id = ok ? q.lastInsertId().toLongLong() : 0;
    if (!ok)
        err = q.lastError().text();
    q.finish();
    if (ok)
        ok = audit(review.reviewer, QStringLiteral("review_") + toString(review.decision), QStringLiteral("annotation"),
                   review.annotationId, QString::number(review.annotationRevision), &err);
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

QVector<Review> ReviewRepository::reviews(qint64 annotationId) const
{
    QVector<Review> out;
    QSqlQuery q(m_db.handle());
    q.prepare(
        QStringLiteral("SELECT id, annotation_id, annotation_revision, decision, reviewer, comment, created_at FROM reviews "
                       "WHERE annotation_id = ? ORDER BY id"));
    q.addBindValue(annotationId);
    if (q.exec()) {
        while (q.next()) {
            Review r;
            r.id = q.value(0).toLongLong();
            r.annotationId = q.value(1).toLongLong();
            r.annotationRevision = q.value(2).toInt();
            r.decision = reviewDecisionFromString(q.value(3).toString()).value_or(ReviewDecision::Accepted);
            r.reviewer = q.value(4).toString();
            r.comment = q.value(5).toString();
            r.createdAt = q.value(6).toString();
            out.push_back(r);
        }
    }
    return out;
}

QVector<qint64> ReviewRepository::annotationsWithDisagreement() const
{
    QVector<qint64> out;
    QSqlQuery q(m_db.handle());
    if (q.exec(QStringLiteral("SELECT DISTINCT annotation_id FROM reviews WHERE decision <> 'accepted' ORDER BY annotation_id")))
        while (q.next())
            out.push_back(q.value(0).toLongLong());
    return out;
}

} // namespace odontary::infra
