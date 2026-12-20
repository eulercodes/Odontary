#include "TestSupport.h"
#include "application/ProjectService.h"

#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;
using app::ProjectService;

TEST(Project, CreateBuildsLayoutAndOpensDatabase)
{
    QTemporaryDir dir;
    ProjectService p;
    QString err;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("Study A"), &err)) << err.toStdString();
    EXPECT_TRUE(p.isOpen());
    EXPECT_EQ(p.name(), QStringLiteral("Study A"));
    EXPECT_TRUE(QFileInfo(p.absolutePath(QStringLiteral("project.db"))).isFile());
    EXPECT_TRUE(QFileInfo(p.absolutePath(QStringLiteral("images/original"))).isDir());
    EXPECT_TRUE(QFileInfo(p.absolutePath(QStringLiteral("images/derived"))).isDir());
    EXPECT_TRUE(QFileInfo(p.absolutePath(QStringLiteral("backups"))).isDir());
}

TEST(Project, CreateRefusesToOverwrite)
{
    QTemporaryDir dir;
    ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("X"), nullptr));
    p.close();
    ProjectService again;
    QString err;
    EXPECT_FALSE(again.create(dir.path(), QStringLiteral("X"), &err));
    EXPECT_FALSE(err.isEmpty());
}

TEST(Project, CreateRejectsEmptyName)
{
    QTemporaryDir dir;
    ProjectService p;
    EXPECT_FALSE(p.create(dir.path(), QStringLiteral("   "), nullptr));
}

TEST(Project, NameIsSanitisedForFilesystem)
{
    QTemporaryDir dir;
    ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("a/b:c"), nullptr));
    EXPECT_EQ(p.name(), QStringLiteral("a_b_c"));
    EXPECT_EQ(QFileInfo(p.rootPath()).dir().absolutePath(), QDir(dir.path()).absolutePath());
}

TEST(Project, OpenExistingProjectPreservesImages)
{
    QTemporaryDir dir;
    const QString img = dir.filePath(QStringLiteral("src/a.png"));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), img));
    QString root;
    {
        ProjectService p;
        ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
        root = p.rootPath();
        ASSERT_EQ(p.importPaths({img}).size(), 1);
        EXPECT_EQ(p.imageCount(), 1);
    }
    ProjectService reopened;
    QString err;
    ASSERT_TRUE(reopened.open(root, &err)) << err.toStdString();
    EXPECT_EQ(reopened.name(), QStringLiteral("P"));
    EXPECT_EQ(reopened.imageCount(), 1);
}

TEST(Project, OpenAcceptsDatabaseFilePath)
{
    QTemporaryDir dir;
    ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    const QString db = p.absolutePath(QStringLiteral("project.db"));
    p.close();
    EXPECT_TRUE(p.open(db, nullptr));
}

TEST(Project, OpenFailsForNonProject)
{
    QTemporaryDir dir;
    ProjectService p;
    QString err;
    EXPECT_FALSE(p.open(dir.path(), &err));
    EXPECT_FALSE(err.isEmpty());
    EXPECT_FALSE(p.isOpen());
}

TEST(Project, BackupAndRestoreRoundTrip)
{
    QTemporaryDir dir;
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 0), dir.filePath(QStringLiteral("s/a.png"))));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 1), dir.filePath(QStringLiteral("s/b.png"))));
    ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    ASSERT_EQ(p.importPaths({dir.filePath(QStringLiteral("s/a.png"))}).size(), 1);

    QString backup, err;
    ASSERT_TRUE(p.backup(&backup, &err)) << err.toStdString();
    EXPECT_TRUE(QFileInfo(backup).isFile());

    ASSERT_EQ(p.importPaths({dir.filePath(QStringLiteral("s/b.png"))}).size(), 1);
    EXPECT_EQ(p.imageCount(), 2);

    ASSERT_TRUE(p.restoreBackup(backup, &err)) << err.toStdString();
    EXPECT_EQ(p.imageCount(), 1);
    EXPECT_TRUE(p.isOpen());
}

TEST(Project, RestoreRejectsCorruptBackup)
{
    QTemporaryDir dir;
    ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    const QString bad = dir.filePath(QStringLiteral("bad.db"));
    ASSERT_TRUE(support::writeBytes(bad, "this is not a sqlite database, just text padding padding padding"));
    QString err;
    EXPECT_FALSE(p.restoreBackup(bad, &err));
    EXPECT_TRUE(p.isOpen());
}

TEST(Project, BackupWithoutProjectFails)
{
    ProjectService p;
    QString file, err;
    EXPECT_FALSE(p.backup(&file, &err));
}
