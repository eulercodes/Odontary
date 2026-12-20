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
