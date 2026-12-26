#include "infrastructure/Database.h"

#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QUuid>
#include <QVector>

namespace odontary::infra
{

namespace
{

struct Migration {
    int version;
    QStringList statements;
};

const QVector<Migration>& migrations()
{
    static const QVector<Migration> all = {
        {1,
         {
             QStringLiteral("CREATE TABLE project_meta ("
                            "key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
             QStringLiteral("CREATE TABLE users ("
                            "id INTEGER PRIMARY KEY, username TEXT NOT NULL UNIQUE, "
                            "display_name TEXT NOT NULL, "
                            "role TEXT NOT NULL CHECK (role IN ('annotator','reviewer','adjudicator','admin')), "
                            "created_at TEXT NOT NULL)"),
             QStringLiteral("CREATE TABLE patients ("
                            "id INTEGER PRIMARY KEY, pseudonym TEXT NOT NULL UNIQUE, created_at TEXT NOT NULL)"),
             QStringLiteral("CREATE TABLE studies ("
                            "id INTEGER PRIMARY KEY, patient_id INTEGER NOT NULL REFERENCES patients(id), "
                            "study_uid TEXT, modality TEXT, created_at TEXT NOT NULL)"),
             QStringLiteral("CREATE INDEX idx_studies_patient ON studies(patient_id)"),
             QStringLiteral("CREATE TABLE images ("
                            "id INTEGER PRIMARY KEY, "
                            "study_id INTEGER REFERENCES studies(id), "
                            "sha256 TEXT NOT NULL UNIQUE, "
                            "original_name TEXT NOT NULL, "
                            "format TEXT NOT NULL, "
                            "original_path TEXT NOT NULL, "
                            "display_path TEXT NOT NULL, "
                            "width INTEGER NOT NULL CHECK (width > 0), "
                            "height INTEGER NOT NULL CHECK (height > 0), "
                            "size_bytes INTEGER NOT NULL, "
                            "quality TEXT NOT NULL, "
                            "dicom_identifiers_present INTEGER NOT NULL DEFAULT 0, "
                            "burned_in_text_reviewed INTEGER NOT NULL DEFAULT 0, "
                            "imported_at TEXT NOT NULL, "
                            "imported_by INTEGER REFERENCES users(id))"),
             QStringLiteral("CREATE INDEX idx_images_study ON images(study_id)"),
             QStringLiteral("CREATE TABLE audit_log ("
                            "id INTEGER PRIMARY KEY, at TEXT NOT NULL, actor TEXT NOT NULL, "
                            "action TEXT NOT NULL, entity TEXT NOT NULL, entity_id INTEGER, detail TEXT)"),
             QStringLiteral("CREATE INDEX idx_audit_entity ON audit_log(entity, entity_id)"),
         }},
        {2,
         {
             QStringLiteral("CREATE TABLE annotations ("
                            "id INTEGER PRIMARY KEY, "
                            "image_id INTEGER NOT NULL REFERENCES images(id), "
                            "category TEXT NOT NULL CHECK (category IN ('caries','impacted_tooth','periapical_lesion')), "
                            "tooth_fdi INTEGER CHECK (tooth_fdi IS NULL OR tooth_fdi IN (%1)), "
                            "quadrant INTEGER CHECK (quadrant IS NULL OR quadrant BETWEEN 1 AND 4), "
                            "status TEXT NOT NULL CHECK (status IN ('present','absent','uncertain')), "
                            "geometry_kind TEXT, geometry_json TEXT, "
                            "confidence TEXT NOT NULL CHECK (confidence IN ('unspecified','low','medium','high')), "
                            "notes TEXT NOT NULL DEFAULT '', "
                            "annotator TEXT NOT NULL CHECK (length(annotator) > 0), "
                            "image_width INTEGER NOT NULL CHECK (image_width > 0), "
                            "image_height INTEGER NOT NULL CHECK (image_height > 0), "
                            "created_at TEXT NOT NULL, modified_at TEXT NOT NULL, "
                            "revision INTEGER NOT NULL CHECK (revision >= 1), "
                            "deleted INTEGER NOT NULL DEFAULT 0 CHECK (deleted IN (0,1)), "
                            "CHECK (status <> 'absent' OR (geometry_kind IS NULL AND geometry_json IS NULL)), "
                            "CHECK (status <> 'present' OR (geometry_kind IS NOT NULL AND geometry_json IS NOT NULL)))")
                 .arg(QStringLiteral(
                     "11,12,13,14,15,16,17,18,21,22,23,24,25,26,27,28,31,32,33,34,35,36,37,38,41,42,43,44,45,46,47,48")),
             QStringLiteral("CREATE INDEX idx_annotations_image ON annotations(image_id, deleted)"),
             QStringLiteral("CREATE INDEX idx_annotations_tooth ON annotations(image_id, tooth_fdi)"),
             QStringLiteral("CREATE TABLE annotation_revisions ("
                            "id INTEGER PRIMARY KEY, "
                            "annotation_id INTEGER NOT NULL REFERENCES annotations(id), "
                            "revision INTEGER NOT NULL, "
                            "change_type TEXT NOT NULL CHECK (change_type IN ('create','update','delete','restore')), "
                            "snapshot_json TEXT NOT NULL, "
                            "changed_at TEXT NOT NULL, changed_by TEXT NOT NULL, "
                            "UNIQUE (annotation_id, revision))"),
             QStringLiteral("CREATE TABLE tooth_status ("
                            "image_id INTEGER NOT NULL REFERENCES images(id), "
                            "tooth_fdi INTEGER NOT NULL CHECK (tooth_fdi IN (%1)), "
                            "status TEXT NOT NULL CHECK (status IN ('present','missing','uncertain','not_assessable')), "
                            "modified_by TEXT NOT NULL, modified_at TEXT NOT NULL, "
                            "PRIMARY KEY (image_id, tooth_fdi))")
                 .arg(QStringLiteral(
                     "11,12,13,14,15,16,17,18,21,22,23,24,25,26,27,28,31,32,33,34,35,36,37,38,41,42,43,44,45,46,47,48")),
         }},
        {3,
         {
             QStringLiteral("INSERT OR IGNORE INTO users (username, display_name, role, created_at) "
                            "VALUES ('local-user', 'Local user', 'admin', strftime('%Y-%m-%dT%H:%M:%SZ', 'now'))"),
             QStringLiteral("CREATE TABLE image_workflow ("
                            "image_id INTEGER PRIMARY KEY REFERENCES images(id), "
                            "annotator_id INTEGER REFERENCES users(id), "
                            "reviewer_id INTEGER REFERENCES users(id), "
                            "status TEXT NOT NULL CHECK (status IN "
                            "('unassigned','assigned','submitted','in_review','returned','approved')), "
                            "updated_at TEXT NOT NULL, updated_by TEXT NOT NULL, "
                            "approved_by INTEGER REFERENCES users(id), approved_at TEXT, "
                            "CHECK (annotator_id IS NULL OR reviewer_id IS NULL OR annotator_id <> reviewer_id), "
                            "CHECK (status <> 'approved' OR (approved_by IS NOT NULL AND approved_at IS NOT NULL)))"),
             QStringLiteral("CREATE TABLE reviews ("
                            "id INTEGER PRIMARY KEY, "
                            "annotation_id INTEGER NOT NULL REFERENCES annotations(id), "
                            "annotation_revision INTEGER NOT NULL, "
                            "decision TEXT NOT NULL CHECK (decision IN "
                            "('accepted','rejected','edited','adjudicated_accepted','adjudicated_rejected')), "
                            "reviewer TEXT NOT NULL CHECK (length(reviewer) > 0), "
                            "comment TEXT NOT NULL DEFAULT '', "
                            "created_at TEXT NOT NULL, "
                            "CHECK (decision <> 'rejected' OR length(trim(comment)) > 0))"),
             QStringLiteral("CREATE INDEX idx_reviews_annotation ON reviews(annotation_id, annotation_revision)"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS annotations_locked_insert BEFORE INSERT ON annotations "
                            "WHEN EXISTS (SELECT 1 FROM image_workflow WHERE image_id = NEW.image_id AND status = 'approved') "
                            "BEGIN SELECT RAISE(ABORT, 'Image is approved and locked'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS annotations_locked_update BEFORE UPDATE ON annotations "
                            "WHEN EXISTS (SELECT 1 FROM image_workflow WHERE image_id = NEW.image_id AND status = 'approved') "
                            "BEGIN SELECT RAISE(ABORT, 'Image is approved and locked'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS tooth_status_locked_insert BEFORE INSERT ON tooth_status "
                            "WHEN EXISTS (SELECT 1 FROM image_workflow WHERE image_id = NEW.image_id AND status = 'approved') "
                            "BEGIN SELECT RAISE(ABORT, 'Image is approved and locked'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS tooth_status_locked_update BEFORE UPDATE ON tooth_status "
                            "WHEN EXISTS (SELECT 1 FROM image_workflow WHERE image_id = NEW.image_id AND status = 'approved') "
                            "BEGIN SELECT RAISE(ABORT, 'Image is approved and locked'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS reviews_no_update BEFORE UPDATE ON reviews "
                            "BEGIN SELECT RAISE(ABORT, 'Reviews are append-only'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS reviews_no_delete BEFORE DELETE ON reviews "
                            "BEGIN SELECT RAISE(ABORT, 'Reviews are append-only'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS revisions_no_update BEFORE UPDATE ON annotation_revisions "
                            "BEGIN SELECT RAISE(ABORT, 'Annotation revisions are append-only'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS revisions_no_delete BEFORE DELETE ON annotation_revisions "
                            "BEGIN SELECT RAISE(ABORT, 'Annotation revisions are append-only'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS audit_no_update BEFORE UPDATE ON audit_log "
                            "BEGIN SELECT RAISE(ABORT, 'The audit log is append-only'); END"),
             QStringLiteral("CREATE TRIGGER IF NOT EXISTS audit_no_delete BEFORE DELETE ON audit_log "
                            "BEGIN SELECT RAISE(ABORT, 'The audit log is append-only'); END"),
         }},
    };
    return all;
}

void setError(QString* target, const QString& text)
{
    if (target)
        *target = text;
}

} // namespace

Database::~Database()
{
    close();
}

int Database::latestSchemaVersion()
{
    return migrations().constLast().version;
}

void Database::dropConnection()
{
    if (m_connection.isEmpty())
        return;
    {
        QSqlDatabase db = QSqlDatabase::database(m_connection, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connection);
    m_connection.clear();
}

bool Database::open(const QString& filePath, QString* error)
{
    close();
    m_connection = QStringLiteral("odontary-") + QUuid::createUuid().toString(QUuid::WithoutBraces);

    bool ok = false;
    QString message;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
        db.setDatabaseName(filePath);
        if (!db.open()) {
            message = db.lastError().text();
        } else {
            QSqlQuery q(db);
            ok = q.exec(QStringLiteral("PRAGMA foreign_keys = ON")) && q.exec(QStringLiteral("PRAGMA synchronous = FULL"));
            if (!ok)
                message = q.lastError().text();
        }
    }
    if (!ok) {
        dropConnection();
        setError(error, QStringLiteral("Cannot open database: %1").arg(message));
        return false;
    }
    if (!migrate(error)) {
        close();
        return false;
    }
    return true;
}

void Database::close()
{
    dropConnection();
}

bool Database::isOpen() const
{
    return !m_connection.isEmpty() && handle().isOpen();
}

QSqlDatabase Database::handle() const
{
    return QSqlDatabase::database(m_connection, false);
}

int Database::schemaVersion() const
{
    QSqlQuery q(handle());
    if (q.exec(QStringLiteral("PRAGMA user_version")) && q.next())
        return q.value(0).toInt();
    return -1;
}

bool Database::migrate(QString* error)
{
    QSqlDatabase db = handle();
    const int current = schemaVersion();
    if (current < 0) {
        setError(error, QStringLiteral("Cannot read database schema version"));
        return false;
    }
    if (current > latestSchemaVersion()) {
        setError(error, QStringLiteral("Project was created by a newer Odontary version (schema %1, supported %2)")
                            .arg(current)
                            .arg(latestSchemaVersion()));
        return false;
    }
    for (const Migration& m : migrations()) {
        if (m.version <= current)
            continue;
        if (!db.transaction()) {
            setError(error, db.lastError().text());
            return false;
        }
        QSqlQuery q(db);
        bool ok = true;
        for (const QString& statement : m.statements) {
            if (!q.exec(statement)) {
                setError(error, QStringLiteral("Migration %1 failed: %2").arg(m.version).arg(q.lastError().text()));
                ok = false;
                break;
            }
        }
        if (ok && !q.exec(QStringLiteral("PRAGMA user_version = %1").arg(m.version))) {
            setError(error, q.lastError().text());
            ok = false;
        }
        q.finish();
        if (!ok) {
            db.rollback();
            return false;
        }
        if (!db.commit()) {
            setError(error, db.lastError().text());
            return false;
        }
    }
    return true;
}

bool Database::backupTo(const QString& destinationFile, QString* error)
{
    if (!isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }
    if (QFile::exists(destinationFile)) {
        setError(error, QStringLiteral("Backup target already exists"));
        return false;
    }
    QString escaped = destinationFile;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    QSqlQuery q(handle());
    if (!q.exec(QStringLiteral("VACUUM INTO '%1'").arg(escaped))) {
        setError(error, q.lastError().text());
        return false;
    }
    return true;
}

} // namespace odontary::infra
