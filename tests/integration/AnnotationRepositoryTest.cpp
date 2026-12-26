#include "TestSupport.h"
#include "application/ProjectService.h"
#include "infrastructure/AnnotationRepository.h"

#include <QSqlQuery>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;

namespace
{

struct AnnotationRepoFixture : ::testing::Test {
    QTemporaryDir dir;
    app::ProjectService project;
    qint64 imageId = 0;
    qint64 otherImageId = 0;

    void SetUp() override
    {
        ASSERT_TRUE(project.create(dir.path(), QStringLiteral("P"), nullptr));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1500, 700, 0), dir.filePath(QStringLiteral("s/a.png"))));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 1), dir.filePath(QStringLiteral("s/b.png"))));
        const auto r = project.importPaths({dir.filePath(QStringLiteral("s/a.png")), dir.filePath(QStringLiteral("s/b.png"))});
        ASSERT_EQ(r.size(), 2);
        imageId = r[0].imageId;
        otherImageId = r[1].imageId;
    }

    Annotation present(int tooth = 16) const
    {
        Annotation a;
        a.imageId = imageId;
        a.category = DiseaseCategory::Caries;
        a.toothFdi = tooth;
        a.status = FindingStatus::Present;
        a.geometry = BoundingBox{0.2, 0.3, 0.1, 0.1};
        a.confidence = Confidence::High;
        a.notes = QStringLiteral("  synthetic note  ");
        a.annotator = QStringLiteral("annotator-1");
        return a;
    }
};

} // namespace

TEST_F(AnnotationRepoFixture, CreateStoresNormalizedGeometryAndImageDimensions)
{
    infra::AnnotationRepository repo(project.database());
    QString err;
    const auto id = repo.create(present(), &err);
    ASSERT_TRUE(id.has_value()) << err.toStdString();
    const auto a = repo.get(*id);
    ASSERT_TRUE(a.has_value());
    EXPECT_EQ(a->imageWidth, 1500);
    EXPECT_EQ(a->imageHeight, 700);
    EXPECT_EQ(a->revision, 1);
    EXPECT_EQ(a->quadrant.value_or(0), 1);
    EXPECT_EQ(a->notes, QStringLiteral("synthetic note"));
    EXPECT_EQ(a->category, DiseaseCategory::Caries);
    ASSERT_TRUE(a->geometry.has_value());
    EXPECT_EQ(std::get<BoundingBox>(*a->geometry), (BoundingBox{0.2, 0.3, 0.1, 0.1}));
    EXPECT_FALSE(a->createdAt.isEmpty());
    EXPECT_EQ(a->createdAt, a->modifiedAt);
}

TEST_F(AnnotationRepoFixture, CreateWithoutNotesStoresEmptyNotes)
{
    infra::AnnotationRepository repo(project.database());
    Annotation a = present();
    a.notes = QString();
    QString err;
    const auto id = repo.create(a, &err);
    ASSERT_TRUE(id.has_value()) << err.toStdString();
    EXPECT_TRUE(repo.get(*id)->notes.isEmpty());
    Annotation edit = *repo.get(*id);
    edit.notes = QString();
    EXPECT_TRUE(repo.update(edit, 1, QStringLiteral("a"), &err)) << err.toStdString();
}

TEST_F(AnnotationRepoFixture, CreateRejectsInvalidAnnotations)
{
    infra::AnnotationRepository repo(project.database());
    QString err;
    Annotation bad = present();
    bad.geometry = BoundingBox{0.9, 0.9, 0.5, 0.5};
    EXPECT_FALSE(repo.create(bad, &err).has_value());
    EXPECT_FALSE(err.isEmpty());
    bad = present();
    bad.imageId = 9999;
    EXPECT_FALSE(repo.create(bad, &err).has_value());
    bad = present();
    bad.toothFdi = 99;
    EXPECT_FALSE(repo.create(bad, &err).has_value());
    EXPECT_TRUE(repo.forImage(imageId).isEmpty());
}

TEST_F(AnnotationRepoFixture, AbsentFindingIsStoredWithoutGeometry)
{
    infra::AnnotationRepository repo(project.database());
    Annotation a = present();
    a.status = FindingStatus::Absent;
    a.geometry.reset();
    QString err;
    const auto id = repo.create(a, &err);
    ASSERT_TRUE(id.has_value()) << err.toStdString();
    EXPECT_FALSE(repo.get(*id)->geometry.has_value());
    a.geometry = BoundingBox{0.1, 0.1, 0.1, 0.1};
    EXPECT_FALSE(repo.create(a, &err).has_value());
}

TEST_F(AnnotationRepoFixture, DatabaseConstraintsRejectAbsentWithGeometryEvenViaRawSql)
{
    QSqlQuery q(project.database().handle());
    const bool ok = q.exec(QStringLiteral("INSERT INTO annotations (image_id, category, status, geometry_kind, geometry_json, "
                                          "confidence, annotator, image_width, "
                                          "image_height, created_at, modified_at, revision) VALUES (%1, 'caries', 'absent', "
                                          "'bbox', '{}', 'low', 'x', 10, 10, 'n', 'n', 1)")
                               .arg(imageId));
    EXPECT_FALSE(ok);
    EXPECT_FALSE(q.exec(QStringLiteral("INSERT INTO annotations (image_id, category, status, confidence, annotator, image_width, "
                                       "image_height, created_at, modified_at, revision) "
                                       "VALUES (%1, 'caries', 'present', 'low', 'x', 10, 10, 'n', 'n', 1)")
                            .arg(imageId)));
    EXPECT_FALSE(q.exec(QStringLiteral("INSERT INTO annotations (image_id, category, tooth_fdi, status, confidence, annotator, "
                                       "image_width, image_height, created_at, modified_at, revision) "
                                       "VALUES (%1, 'caries', 55, 'uncertain', 'low', 'x', 10, 10, 'n', 'n', 1)")
                            .arg(imageId)));
}

TEST_F(AnnotationRepoFixture, UpdateBumpsRevisionAndKeepsHistory)
{
    infra::AnnotationRepository repo(project.database());
    const auto id = repo.create(present(), nullptr);
    ASSERT_TRUE(id.has_value());
    Annotation edit = *repo.get(*id);
    edit.category = DiseaseCategory::PeriapicalLesion;
    edit.geometry = BoundingBox{0.3, 0.3, 0.2, 0.2};
    QString err;
    ASSERT_TRUE(repo.update(edit, 1, QStringLiteral("reviewer-1"), &err)) << err.toStdString();

    const auto now = repo.get(*id);
    EXPECT_EQ(now->revision, 2);
    EXPECT_EQ(now->category, DiseaseCategory::PeriapicalLesion);
    EXPECT_EQ(now->annotator, QStringLiteral("annotator-1"));

    const auto history = repo.history(*id);
    ASSERT_EQ(history.size(), 2);
    EXPECT_EQ(history[0].changeType, QStringLiteral("create"));
    EXPECT_EQ(history[0].snapshot.category, DiseaseCategory::Caries);
    EXPECT_EQ(history[1].changeType, QStringLiteral("update"));
    EXPECT_EQ(history[1].changedBy, QStringLiteral("reviewer-1"));
    EXPECT_EQ(history[1].snapshot.category, DiseaseCategory::PeriapicalLesion);
}

TEST_F(AnnotationRepoFixture, StaleRevisionIsRejected)
{
    infra::AnnotationRepository repo(project.database());
    const auto id = repo.create(present(), nullptr);
    Annotation edit = *repo.get(*id);
    ASSERT_TRUE(repo.update(edit, 1, QStringLiteral("a"), nullptr));
    QString err;
    EXPECT_FALSE(repo.update(edit, 1, QStringLiteral("b"), &err));
    EXPECT_NE(err.indexOf(QStringLiteral("modified")), -1);
    EXPECT_EQ(repo.get(*id)->revision, 2);
}

TEST_F(AnnotationRepoFixture, UpdateCannotChangeImmutableFields)
{
    infra::AnnotationRepository repo(project.database());
    const auto id = repo.create(present(), nullptr);
    Annotation edit = *repo.get(*id);
    edit.imageId = otherImageId;
    edit.annotator = QStringLiteral("someone-else");
    ASSERT_TRUE(repo.update(edit, 1, QStringLiteral("a"), nullptr));
    const auto a = repo.get(*id);
    EXPECT_EQ(a->imageId, imageId);
    EXPECT_EQ(a->annotator, QStringLiteral("annotator-1"));
}

TEST_F(AnnotationRepoFixture, RemoveIsSoftAndRestorable)
{
    infra::AnnotationRepository repo(project.database());
    const auto id = repo.create(present(), nullptr);
    QString err;
    ASSERT_TRUE(repo.remove(*id, 1, QStringLiteral("a"), &err)) << err.toStdString();
    EXPECT_TRUE(repo.forImage(imageId).isEmpty());
    ASSERT_TRUE(repo.get(*id).has_value());
    EXPECT_TRUE(repo.get(*id)->deleted);
    EXPECT_EQ(repo.get(*id)->revision, 2);
    EXPECT_FALSE(repo.remove(*id, 2, QStringLiteral("a"), &err));

    ASSERT_TRUE(repo.restore(*repo.get(*id), 2, QStringLiteral("a"), &err)) << err.toStdString();
    EXPECT_EQ(repo.forImage(imageId).size(), 1);
    EXPECT_EQ(repo.get(*id)->revision, 3);
    const auto history = repo.history(*id);
    ASSERT_EQ(history.size(), 3);
    EXPECT_EQ(history[1].changeType, QStringLiteral("delete"));
    EXPECT_EQ(history[2].changeType, QStringLiteral("restore"));
}

TEST_F(AnnotationRepoFixture, FilterByToothAndImage)
{
    infra::AnnotationRepository repo(project.database());
    ASSERT_TRUE(repo.create(present(16), nullptr));
    ASSERT_TRUE(repo.create(present(16), nullptr));
    ASSERT_TRUE(repo.create(present(36), nullptr));
    Annotation other = present(16);
    other.imageId = otherImageId;
    ASSERT_TRUE(repo.create(other, nullptr));

    EXPECT_EQ(repo.forImage(imageId).size(), 3);
    EXPECT_EQ(repo.forImage(imageId, 16).size(), 2);
    EXPECT_EQ(repo.forImage(imageId, 36).size(), 1);
    EXPECT_TRUE(repo.forImage(imageId, 48).isEmpty());
    EXPECT_EQ(repo.forImage(otherImageId).size(), 1);
}

TEST_F(AnnotationRepoFixture, MultipleFindingsOnSameTooth)
{
    infra::AnnotationRepository repo(project.database());
    Annotation caries = present(46);
    Annotation lesion = present(46);
    lesion.category = DiseaseCategory::PeriapicalLesion;
    ASSERT_TRUE(repo.create(caries, nullptr));
    ASSERT_TRUE(repo.create(lesion, nullptr));
    EXPECT_EQ(repo.forImage(imageId, 46).size(), 2);
}

TEST_F(AnnotationRepoFixture, ToothStatusesAreStoredPerImage)
{
    infra::AnnotationRepository repo(project.database());
    QString err;
    ASSERT_TRUE(repo.setToothStatus(imageId, 18, ToothStatus::Missing, QStringLiteral("a"), &err)) << err.toStdString();
    ASSERT_TRUE(repo.setToothStatus(imageId, 26, ToothStatus::Uncertain, QStringLiteral("a"), nullptr));
    ASSERT_TRUE(repo.setToothStatus(imageId, 18, ToothStatus::NotAssessable, QStringLiteral("a"), nullptr));
    const auto statuses = repo.toothStatuses(imageId);
    EXPECT_EQ(statuses.size(), 2);
    EXPECT_EQ(statuses.value(18), ToothStatus::NotAssessable);
    EXPECT_EQ(statuses.value(26), ToothStatus::Uncertain);
    EXPECT_TRUE(repo.toothStatuses(otherImageId).isEmpty());
    EXPECT_FALSE(repo.setToothStatus(imageId, 55, ToothStatus::Present, QStringLiteral("a"), &err));
    EXPECT_FALSE(repo.setToothStatus(99999, 11, ToothStatus::Present, QStringLiteral("a"), &err));
}

TEST_F(AnnotationRepoFixture, AnnotationsPersistAcrossReopen)
{
    qint64 id = 0;
    {
        infra::AnnotationRepository repo(project.database());
        id = repo.create(present(), nullptr).value();
    }
    const QString root = project.rootPath();
    project.close();
    app::ProjectService reopened;
    ASSERT_TRUE(reopened.open(root, nullptr));
    infra::AnnotationRepository repo(reopened.database());
    const auto a = repo.get(id);
    ASSERT_TRUE(a.has_value());
    EXPECT_EQ(a->toothFdi.value_or(0), 16);
    EXPECT_EQ(repo.history(id).size(), 1);
}

TEST_F(AnnotationRepoFixture, MigrationFromVersionOneAddsAnnotationTables)
{
    const QString root = project.rootPath();
    {
        QSqlQuery q(project.database().handle());
        ASSERT_TRUE(q.exec(QStringLiteral("DROP TABLE reviews")));
        ASSERT_TRUE(q.exec(QStringLiteral("DROP TABLE image_workflow")));
        ASSERT_TRUE(q.exec(QStringLiteral("DROP TABLE tooth_status")));
        ASSERT_TRUE(q.exec(QStringLiteral("DROP TABLE annotation_revisions")));
        ASSERT_TRUE(q.exec(QStringLiteral("DROP TABLE annotations")));
        ASSERT_TRUE(q.exec(QStringLiteral("PRAGMA user_version = 1")));
    }
    project.close();
    app::ProjectService reopened;
    QString err;
    ASSERT_TRUE(reopened.open(root, &err)) << err.toStdString();
    EXPECT_EQ(reopened.database().schemaVersion(), infra::Database::latestSchemaVersion());
    EXPECT_EQ(reopened.imageCount(), 2);
    infra::AnnotationRepository repo(reopened.database());
    EXPECT_TRUE(repo.create(present(), &err).has_value()) << err.toStdString();
}
