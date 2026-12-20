#include "infrastructure/Database.h"

#include <QSqlQuery>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary::infra;

TEST(Database, FreshDatabaseMigratesToLatest)
{
    QTemporaryDir dir;
    Database db;
    QString err;
    ASSERT_TRUE(db.open(dir.filePath(QStringLiteral("p.db")), &err)) << err.toStdString();
    EXPECT_EQ(db.schemaVersion(), Database::latestSchemaVersion());
}

TEST(Database, ReopenIsIdempotent)
{
    QTemporaryDir dir;
    const QString file = dir.filePath(QStringLiteral("p.db"));
    {
        Database db;
        ASSERT_TRUE(db.open(file, nullptr));
        QSqlQuery q(db.handle());
        ASSERT_TRUE(q.exec(QStringLiteral("INSERT INTO project_meta (key, value) VALUES ('k', 'v')")));
    }
    Database db;
    QString err;
    ASSERT_TRUE(db.open(file, &err)) << err.toStdString();
    QSqlQuery q(db.handle());
    ASSERT_TRUE(q.exec(QStringLiteral("SELECT value FROM project_meta WHERE key = 'k'")));
    ASSERT_TRUE(q.next());
    EXPECT_EQ(q.value(0).toString(), QStringLiteral("v"));
}

TEST(Database, ForeignKeysAreEnforced)
{
    QTemporaryDir dir;
    Database db;
    ASSERT_TRUE(db.open(dir.filePath(QStringLiteral("p.db")), nullptr));
    QSqlQuery q(db.handle());
    EXPECT_FALSE(q.exec(QStringLiteral("INSERT INTO studies (patient_id, created_at) VALUES (999, 'x')")));
}

TEST(Database, NewerSchemaIsRejected)
{
    QTemporaryDir dir;
    const QString file = dir.filePath(QStringLiteral("p.db"));
    {
        Database db;
        ASSERT_TRUE(db.open(file, nullptr));
        QSqlQuery q(db.handle());
        ASSERT_TRUE(q.exec(QStringLiteral("PRAGMA user_version = %1").arg(Database::latestSchemaVersion() + 5)));
    }
    Database db;
    QString err;
    EXPECT_FALSE(db.open(file, &err));
    EXPECT_FALSE(err.isEmpty());
}

TEST(Database, DuplicateHashRejectedByConstraint)
{
    QTemporaryDir dir;
    Database db;
    ASSERT_TRUE(db.open(dir.filePath(QStringLiteral("p.db")), nullptr));
    const QString insert = QStringLiteral("INSERT INTO images (sha256, original_name, format, original_path, display_path, "
                                          "width, height, size_bytes, quality, imported_at) "
                                          "VALUES ('h', 'a.png', 'PNG', 'a', 'a', 10, 10, 1, 'ok', 'now')");
    QSqlQuery q(db.handle());
    EXPECT_TRUE(q.exec(insert));
    EXPECT_FALSE(q.exec(insert));
}
