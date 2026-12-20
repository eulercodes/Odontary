#include "TestSupport.h"
#include "application/AnnotationService.h"
#include "application/ProjectService.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;

namespace
{

struct AnnotationServiceFixture : ::testing::Test {
    QTemporaryDir dir;
    app::ProjectService project;
    qint64 imageId = 0;

    void SetUp() override
    {
        ASSERT_TRUE(project.create(dir.path(), QStringLiteral("P"), nullptr));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1500, 700, 0), dir.filePath(QStringLiteral("s/a.png"))));
        const auto r = project.importPaths({dir.filePath(QStringLiteral("s/a.png"))});
        ASSERT_EQ(r.size(), 1);
        imageId = r[0].imageId;
    }

    Annotation box(double x) const
    {
        Annotation a;
        a.imageId = imageId;
        a.toothFdi = 26;
        a.geometry = BoundingBox{x, 0.2, 0.1, 0.1};
        return a;
    }
};

} // namespace

TEST_F(AnnotationServiceFixture, CreateUndoRedo)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("annotator-1"));
    QString err;
    const auto id = svc.create(box(0.1), &err);
    ASSERT_TRUE(id.has_value()) << err.toStdString();
    EXPECT_EQ(repo.get(*id)->annotator, QStringLiteral("annotator-1"));
    EXPECT_TRUE(svc.canUndo());
    EXPECT_FALSE(svc.canRedo());

    ASSERT_TRUE(svc.undo(&err)) << err.toStdString();
    EXPECT_TRUE(repo.forImage(imageId).isEmpty());
    EXPECT_TRUE(svc.canRedo());

    ASSERT_TRUE(svc.redo(&err)) << err.toStdString();
    ASSERT_EQ(repo.forImage(imageId).size(), 1);
    EXPECT_EQ(repo.forImage(imageId)[0].id, *id);
}

TEST_F(AnnotationServiceFixture, UpdateUndoRedoRestoresGeometry)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("a"));
    const auto id = svc.create(box(0.1), nullptr);
    Annotation edit = *repo.get(*id);
    edit.geometry = BoundingBox{0.5, 0.5, 0.2, 0.2};
    QString err;
    ASSERT_TRUE(svc.update(edit, &err)) << err.toStdString();
    EXPECT_EQ(std::get<BoundingBox>(*repo.get(*id)->geometry).x, 0.5);

    ASSERT_TRUE(svc.undo(&err)) << err.toStdString();
    EXPECT_EQ(std::get<BoundingBox>(*repo.get(*id)->geometry).x, 0.1);
    ASSERT_TRUE(svc.redo(&err)) << err.toStdString();
    EXPECT_EQ(std::get<BoundingBox>(*repo.get(*id)->geometry).x, 0.5);
    EXPECT_GE(repo.get(*id)->revision, 4);
}

TEST_F(AnnotationServiceFixture, DeleteUndoRedo)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("a"));
    const auto id = svc.create(box(0.1), nullptr);
    QString err;
    ASSERT_TRUE(svc.remove(*id, &err)) << err.toStdString();
    EXPECT_TRUE(repo.forImage(imageId).isEmpty());
    ASSERT_TRUE(svc.undo(&err)) << err.toStdString();
    EXPECT_EQ(repo.forImage(imageId).size(), 1);
    ASSERT_TRUE(svc.redo(&err)) << err.toStdString();
    EXPECT_TRUE(repo.forImage(imageId).isEmpty());
}

TEST_F(AnnotationServiceFixture, NewActionClearsRedoStack)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("a"));
    ASSERT_TRUE(svc.create(box(0.1), nullptr));
    ASSERT_TRUE(svc.undo(nullptr));
    EXPECT_TRUE(svc.canRedo());
    ASSERT_TRUE(svc.create(box(0.3), nullptr));
    EXPECT_FALSE(svc.canRedo());
}

TEST_F(AnnotationServiceFixture, FailedOperationDoesNotAlterUndoStack)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("a"));
    Annotation bad = box(0.95);
    QString err;
    EXPECT_FALSE(svc.create(bad, &err).has_value());
    EXPECT_FALSE(svc.canUndo());
    EXPECT_FALSE(svc.undo(&err));
}

TEST_F(AnnotationServiceFixture, LongSequenceUndoesInReverseOrder)
{
    infra::AnnotationRepository repo(project.database());
    app::AnnotationService svc(repo, QStringLiteral("a"));
    for (int i = 0; i < 5; ++i)
        ASSERT_TRUE(svc.create(box(0.05 + i * 0.15), nullptr));
    EXPECT_EQ(repo.forImage(imageId).size(), 5);
    for (int i = 4; i >= 0; --i) {
        ASSERT_TRUE(svc.undo(nullptr));
        EXPECT_EQ(repo.forImage(imageId).size(), i);
    }
    EXPECT_FALSE(svc.canUndo());
    for (int i = 1; i <= 5; ++i) {
        ASSERT_TRUE(svc.redo(nullptr));
        EXPECT_EQ(repo.forImage(imageId).size(), i);
    }
}
