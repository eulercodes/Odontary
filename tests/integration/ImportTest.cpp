#include "TestSupport.h"
#include "application/ProjectService.h"
#include "infrastructure/Hashing.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;
using app::ProjectService;
using domain::ImportResult;

namespace
{

struct ImportFixture : ::testing::Test {
    QTemporaryDir dir;
    ProjectService project;

    void SetUp() override
    {
        ASSERT_TRUE(dir.isValid());
        QString err;
        ASSERT_TRUE(project.create(dir.path(), QStringLiteral("P"), &err)) << err.toStdString();
    }

    QString src(const QString& name) const { return dir.filePath(QStringLiteral("src/") + name); }

    int storedFileCount() const
    {
        int n = 0;
        QDirIterator it(project.absolutePath(QStringLiteral("images")), QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            ++n;
        }
        return n;
    }
};

} // namespace

TEST_F(ImportFixture, ImportsPngWithMetadata)
{
    ASSERT_TRUE(support::savePng(support::syntheticImage(1500, 700), src(QStringLiteral("a.png"))));
    const auto results = project.importPaths({src(QStringLiteral("a.png"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Imported) << results[0].message.toStdString();

    const auto rec = project.image(results[0].imageId);
    ASSERT_TRUE(rec.has_value());
    EXPECT_EQ(rec->format, QStringLiteral("PNG"));
    EXPECT_EQ(rec->width, 1500);
    EXPECT_EQ(rec->height, 700);
    EXPECT_EQ(rec->quality, domain::QualityStatus::Ok);
    EXPECT_EQ(rec->originalName, QStringLiteral("a.png"));
    EXPECT_EQ(rec->sha256, infra::sha256OfFile(src(QStringLiteral("a.png"))));
    EXPECT_FALSE(rec->burnedInTextReviewed);
}

TEST_F(ImportFixture, ImportsJpeg)
{
    ASSERT_TRUE(QDir().mkpath(dir.filePath(QStringLiteral("src"))));
    ASSERT_TRUE(support::syntheticImage(1300, 650).save(src(QStringLiteral("b.jpg")), "JPEG", 90));
    const auto results = project.importPaths({src(QStringLiteral("b.jpg"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Imported) << results[0].message.toStdString();
    EXPECT_EQ(project.image(results[0].imageId)->format, QStringLiteral("JPEG"));
}

TEST_F(ImportFixture, ImportsTiffWhenPluginAvailable)
{
    if (!QImageReader::supportedImageFormats().contains("tiff"))
        GTEST_SKIP() << "Qt TIFF plugin not available";
    ASSERT_TRUE(QDir().mkpath(dir.filePath(QStringLiteral("src"))));
    ASSERT_TRUE(support::syntheticImage(1200, 600).save(src(QStringLiteral("c.tif")), "TIFF"));
    const auto results = project.importPaths({src(QStringLiteral("c.tif"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Imported) << results[0].message.toStdString();
    EXPECT_EQ(project.image(results[0].imageId)->format, QStringLiteral("TIFF"));
}

TEST_F(ImportFixture, DuplicateContentDetectedByHashRegardlessOfName)
{
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), src(QStringLiteral("a.png"))));
    ASSERT_TRUE(QFile::copy(src(QStringLiteral("a.png")), src(QStringLiteral("renamed copy.png"))));
    const auto results = project.importPaths({src(QStringLiteral("a.png")), src(QStringLiteral("renamed copy.png"))});
    ASSERT_EQ(results.size(), 2);
    EXPECT_EQ(results[0].status, ImportResult::Status::Imported);
    EXPECT_EQ(results[1].status, ImportResult::Status::Duplicate);
    EXPECT_EQ(results[1].imageId, results[0].imageId);
    EXPECT_EQ(project.imageCount(), 1);
    EXPECT_EQ(storedFileCount(), 1);
}

TEST_F(ImportFixture, OriginalIsPreservedAndStoredCopyIsIdentical)
{
    const QString source = src(QStringLiteral("a.png"));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), source));
    const QString before = infra::sha256OfFile(source);
    const auto results = project.importPaths({source});
    ASSERT_EQ(results.size(), 1);
    EXPECT_TRUE(QFileInfo(source).exists());
    EXPECT_EQ(infra::sha256OfFile(source), before);
    const auto rec = project.image(results[0].imageId);
    ASSERT_TRUE(rec.has_value());
    EXPECT_EQ(infra::sha256OfFile(project.absolutePath(rec->originalPath)), before);
}

TEST_F(ImportFixture, StoredPathsAreRelative)
{
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), src(QStringLiteral("a.png"))));
    const auto results = project.importPaths({src(QStringLiteral("a.png"))});
    const auto rec = project.image(results[0].imageId);
    ASSERT_TRUE(rec.has_value());
    EXPECT_FALSE(QFileInfo(rec->originalPath).isAbsolute());
    EXPECT_FALSE(QFileInfo(rec->displayPath).isAbsolute());
}

TEST_F(ImportFixture, CorruptImageFailsCleanly)
{
    ASSERT_TRUE(support::writeBytes(src(QStringLiteral("bad.png")), "\x89PNG\r\n\x1a\nnot really a png"));
    const auto results = project.importPaths({src(QStringLiteral("bad.png"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Failed);
    EXPECT_FALSE(results[0].message.isEmpty());
    EXPECT_EQ(project.imageCount(), 0);
    EXPECT_EQ(storedFileCount(), 0);
}

TEST_F(ImportFixture, UnsupportedExtensionFails)
{
    ASSERT_TRUE(support::writeBytes(src(QStringLiteral("notes.txt")), "hello"));
    const auto results = project.importPaths({src(QStringLiteral("notes.txt"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Failed);
}

TEST_F(ImportFixture, MissingFileFails)
{
    const auto results = project.importPaths({src(QStringLiteral("nope.png"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, ImportResult::Status::Failed);
}

TEST_F(ImportFixture, FolderImportIsRecursiveAndSkipsUnsupportedFiles)
{
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 0), src(QStringLiteral("a.png"))));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 1), src(QStringLiteral("nested/deeper/b.png"))));
    ASSERT_TRUE(support::writeBytes(src(QStringLiteral("readme.txt")), "ignored"));
    const auto results = project.importPaths({dir.filePath(QStringLiteral("src"))});
    EXPECT_EQ(results.size(), 2);
    EXPECT_EQ(project.imageCount(), 2);
}

TEST_F(ImportFixture, ProgressCallbackCanCancel)
{
    for (int i = 0; i < 3; ++i)
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, i), src(QStringLiteral("i%1.png").arg(i))));
    int calls = 0;
    const auto results = project.importPaths({dir.filePath(QStringLiteral("src"))}, [&calls](int, int) { return ++calls <= 1; });
    EXPECT_LT(results.size(), 3);
    EXPECT_EQ(project.imageCount(), static_cast<int>(results.size()));
}

TEST_F(ImportFixture, ImportWritesAuditEntry)
{
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), src(QStringLiteral("a.png"))));
    ASSERT_EQ(project.importPaths({src(QStringLiteral("a.png"))}).size(), 1);
    QSqlQuery q(project.database().handle());
    ASSERT_TRUE(q.exec(QStringLiteral("SELECT COUNT(*) FROM audit_log WHERE action = 'import' AND entity = 'image'")));
    ASSERT_TRUE(q.next());
    EXPECT_EQ(q.value(0).toInt(), 1);
}

TEST_F(ImportFixture, QualityRecordedForDarkImage)
{
    ASSERT_TRUE(support::savePng(support::uniformImage(1500, 700, 3), src(QStringLiteral("dark.png"))));
    const auto results = project.importPaths({src(QStringLiteral("dark.png"))});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(project.image(results[0].imageId)->quality, domain::QualityStatus::TooDark);
}

TEST_F(ImportFixture, ImportWithoutOpenProjectDoesNothing)
{
    ProjectService closed;
    EXPECT_TRUE(closed.importPaths({src(QStringLiteral("a.png"))}).isEmpty());
}
