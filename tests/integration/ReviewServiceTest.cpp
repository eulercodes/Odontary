#include "TestSupport.h"
#include "application/AnnotationService.h"
#include "application/ProjectService.h"
#include "application/ReviewService.h"

#include <QSqlQuery>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;
using app::EditMode;

namespace
{

struct ReviewFixture : ::testing::Test {
    QTemporaryDir dir;
    app::ProjectService project;
    std::unique_ptr<infra::AnnotationRepository> annotations;
    std::unique_ptr<infra::ReviewRepository> reviewRepo;
    std::unique_ptr<app::ReviewService> svc;
    User admin, ann1, ann2, rev1, rev2, adj;
    qint64 imageId = 0;
    qint64 image2Id = 0;

    void SetUp() override
    {
        ASSERT_TRUE(project.create(dir.path(), QStringLiteral("P"), nullptr));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 0), dir.filePath(QStringLiteral("s/a.png"))));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 1), dir.filePath(QStringLiteral("s/b.png"))));
        const auto r = project.importPaths({dir.filePath(QStringLiteral("s/a.png")), dir.filePath(QStringLiteral("s/b.png"))});
        ASSERT_EQ(r.size(), 2);
        imageId = r[0].imageId;
        image2Id = r[1].imageId;
        annotations = std::make_unique<infra::AnnotationRepository>(project.database());
        reviewRepo = std::make_unique<infra::ReviewRepository>(project.database());
        svc = std::make_unique<app::ReviewService>(*reviewRepo, *annotations);
        admin = reviewRepo->userByName(QStringLiteral("local-user")).value();
        ann1 = make(QStringLiteral("ann1"), Role::Annotator);
        ann2 = make(QStringLiteral("ann2"), Role::Annotator);
        rev1 = make(QStringLiteral("rev1"), Role::Reviewer);
        rev2 = make(QStringLiteral("rev2"), Role::Reviewer);
        adj = make(QStringLiteral("adj1"), Role::Adjudicator);
    }

    User make(const QString& name, Role role)
    {
        QString err;
        const auto id = svc->createUser(admin, name, name.toUpper(), role, &err);
        EXPECT_TRUE(id.has_value()) << err.toStdString();
        return svc->user(id.value_or(0)).value_or(User{});
    }

    qint64 annotate(const User& by, qint64 image, double x = 0.1, int tooth = 16)
    {
        Annotation a;
        a.imageId = image;
        a.toothFdi = tooth;
        a.annotator = by.username;
        a.geometry = BoundingBox{x, 0.2, 0.1, 0.1};
        QString err;
        const auto id = annotations->create(a, &err);
        EXPECT_TRUE(id.has_value()) << err.toStdString();
        return id.value_or(0);
    }

    void submitAs(const User& by, qint64 image)
    {
        QString err;
        ASSERT_TRUE(svc->submitForReview(by, image, &err)) << err.toStdString();
    }
};

} // namespace

TEST_F(ReviewFixture, MigrationCreatesLocalAdmin)
{
    EXPECT_EQ(admin.role, Role::Admin);
    EXPECT_EQ(admin.username, QStringLiteral("local-user"));
}

TEST_F(ReviewFixture, OnlyAdminCreatesUsersAndNamesAreValidated)
{
    QString err;
    EXPECT_FALSE(svc->createUser(ann1, QStringLiteral("zed"), QStringLiteral("Zed"), Role::Annotator, &err).has_value());
    EXPECT_FALSE(svc->createUser(admin, QStringLiteral("Bad Name"), QStringLiteral("x"), Role::Annotator, &err).has_value());
    EXPECT_FALSE(svc->createUser(admin, QStringLiteral("ann1"), QStringLiteral("dup"), Role::Annotator, &err).has_value());
    EXPECT_FALSE(svc->createUser(admin, QStringLiteral("zed"), QStringLiteral("  "), Role::Annotator, &err).has_value());
    EXPECT_TRUE(svc->createUser(admin, QStringLiteral("zed"), QStringLiteral("Zed"), Role::Annotator, &err).has_value());
}

TEST_F(ReviewFixture, RoleChangesAreAdminOnlyAndLastAdminIsProtected)
{
    QString err;
    EXPECT_FALSE(svc->changeRole(ann1, rev1.id, Role::Adjudicator, &err));
    EXPECT_TRUE(svc->changeRole(admin, rev1.id, Role::Adjudicator, &err)) << err.toStdString();
    EXPECT_EQ(svc->user(rev1.id)->role, Role::Adjudicator);
    EXPECT_FALSE(svc->changeRole(admin, admin.id, Role::Annotator, &err));
    EXPECT_TRUE(svc->createUser(admin, QStringLiteral("admin2"), QStringLiteral("Admin 2"), Role::Admin, nullptr).has_value());
    EXPECT_TRUE(svc->changeRole(admin, admin.id, Role::Annotator, &err)) << err.toStdString();
}

TEST_F(ReviewFixture, AnnotationPhasePermissions)
{
    EXPECT_EQ(svc->actionsFor(ann1, imageId).editMode, EditMode::Annotate);
    EXPECT_EQ(svc->actionsFor(admin, imageId).editMode, EditMode::Annotate);
    EXPECT_EQ(svc->actionsFor(rev1, imageId).editMode, EditMode::None);
    EXPECT_FALSE(svc->actionsFor(rev1, imageId).editDeniedReason.isEmpty());
    EXPECT_TRUE(svc->actionsFor(admin, imageId).canAssign);
    EXPECT_FALSE(svc->actionsFor(ann1, imageId).canAssign);
}

TEST_F(ReviewFixture, AssignmentRestrictsWhoCanAnnotate)
{
    QString err;
    ASSERT_TRUE(svc->assign(admin, imageId, ann1.id, rev1.id, &err)) << err.toStdString();
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::Assigned);
    EXPECT_EQ(svc->actionsFor(ann1, imageId).editMode, EditMode::Annotate);
    EXPECT_EQ(svc->actionsFor(ann2, imageId).editMode, EditMode::None);
    EXPECT_NE(svc->actionsFor(ann2, imageId).editDeniedReason.indexOf(QStringLiteral("assigned")), -1);
    EXPECT_EQ(svc->actionsFor(admin, imageId).editMode, EditMode::Annotate);
    EXPECT_EQ(svc->workflow(image2Id).status, WorkflowStatus::Unassigned);
}

TEST_F(ReviewFixture, AssignValidatesRolesIndependenceAndPermission)
{
    QString err;
    EXPECT_FALSE(svc->assign(ann1, imageId, ann1.id, rev1.id, &err));
    EXPECT_FALSE(svc->assign(admin, imageId, rev1.id, std::nullopt, &err));
    EXPECT_FALSE(svc->assign(admin, imageId, ann1.id, ann2.id, &err));
    EXPECT_FALSE(svc->assign(admin, imageId, 9999, std::nullopt, &err));
    EXPECT_FALSE(svc->assign(admin, imageId, admin.id, admin.id, &err));
    annotate(ann2, imageId);
    EXPECT_TRUE(svc->assign(admin, imageId, ann1.id, rev1.id, &err)) << err.toStdString();
    User annotatorReviewer = make(QStringLiteral("dual"), Role::Admin);
    annotate(annotatorReviewer, image2Id);
    EXPECT_FALSE(svc->assign(admin, image2Id, ann1.id, annotatorReviewer.id, &err));
    EXPECT_NE(err.indexOf(QStringLiteral("annotated")), -1);
}

TEST_F(ReviewFixture, SubmitRequiresAnnotationAndLocksAnnotatorOut)
{
    QString err;
    EXPECT_FALSE(svc->submitForReview(ann1, imageId, &err));
    EXPECT_NE(err.indexOf(QStringLiteral("absent")), -1);
    EXPECT_FALSE(svc->actionsFor(ann1, imageId).canSubmit);
    annotate(ann1, imageId);
    EXPECT_TRUE(svc->actionsFor(ann1, imageId).canSubmit);
    submitAs(ann1, imageId);
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::Submitted);
    EXPECT_EQ(svc->workflow(imageId).annotatorId.value_or(0), ann1.id);
    EXPECT_FALSE(svc->checkAnnotatorEdit(ann1, imageId, &err));
    EXPECT_FALSE(svc->submitForReview(ann1, imageId, &err));
}

TEST_F(ReviewFixture, AbsentFindingCountsAsAnnotationForSubmission)
{
    Annotation absent;
    absent.imageId = imageId;
    absent.status = FindingStatus::Absent;
    absent.annotator = ann1.username;
    ASSERT_TRUE(annotations->create(absent, nullptr).has_value());
    QString err;
    EXPECT_TRUE(svc->submitForReview(ann1, imageId, &err)) << err.toStdString();
}

TEST_F(ReviewFixture, AnnotatorCannotReviewOwnWork)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    QString err;
    EXPECT_FALSE(svc->actionsFor(ann1, imageId).canReview);
    EXPECT_FALSE(svc->decide(ann1, a, ReviewDecision::Accepted, QString(), &err));
    EXPECT_TRUE(svc->actionsFor(admin, imageId).canReview);
    User adminAnnotator = make(QStringLiteral("adm2"), Role::Admin);
    const qint64 b = annotate(adminAnnotator, image2Id);
    submitAs(adminAnnotator, image2Id);
    EXPECT_FALSE(svc->decide(adminAnnotator, b, ReviewDecision::Accepted, QString(), &err));
    EXPECT_FALSE(svc->approve(adminAnnotator, image2Id, &err));
}

TEST_F(ReviewFixture, OnlyAssignedReviewerOrSeniorRolesMayReview)
{
    annotate(ann1, imageId);
    ASSERT_TRUE(svc->assign(admin, imageId, ann1.id, rev1.id, nullptr));
    submitAs(ann1, imageId);
    EXPECT_TRUE(svc->actionsFor(rev1, imageId).canReview);
    EXPECT_FALSE(svc->actionsFor(rev2, imageId).canReview);
    EXPECT_TRUE(svc->actionsFor(adj, imageId).canReview);
    EXPECT_TRUE(svc->actionsFor(admin, imageId).canReview);
    EXPECT_FALSE(svc->actionsFor(ann2, imageId).canReview);
}

TEST_F(ReviewFixture, AcceptAllAndApprove)
{
    const qint64 a = annotate(ann1, imageId, 0.1, 16);
    const qint64 b = annotate(ann1, imageId, 0.4, 26);
    submitAs(ann1, imageId);
    QString err;
    EXPECT_FALSE(svc->actionsFor(rev1, imageId).canApprove);
    EXPECT_FALSE(svc->approve(rev1, imageId, &err));
    EXPECT_NE(err.indexOf(QStringLiteral("not been reviewed")), -1);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), &err)) << err.toStdString();
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::InReview);
    EXPECT_FALSE(svc->actionsFor(rev1, imageId).canApprove);
    ASSERT_TRUE(svc->decide(rev1, b, ReviewDecision::Accepted, QStringLiteral("looks right"), &err));
    EXPECT_TRUE(svc->actionsFor(rev1, imageId).canApprove);
    ASSERT_TRUE(svc->approve(rev1, imageId, &err)) << err.toStdString();
    const ImageWorkflow wf = svc->workflow(imageId);
    EXPECT_EQ(wf.status, WorkflowStatus::Approved);
    EXPECT_EQ(wf.approvedBy.value_or(0), rev1.id);
    EXPECT_FALSE(wf.approvedAt.isEmpty());
    EXPECT_EQ(svc->referenceLabels(imageId).size(), 2);
}

TEST_F(ReviewFixture, ReferenceLabelsEmptyUntilApproved)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    EXPECT_TRUE(svc->referenceLabels(imageId).isEmpty());
}

TEST_F(ReviewFixture, RejectRequiresReasonAndBlocksApproval)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    QString err;
    EXPECT_FALSE(svc->decide(rev1, a, ReviewDecision::Rejected, QStringLiteral("   "), &err));
    EXPECT_NE(err.indexOf(QStringLiteral("reason")), -1);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Rejected, QStringLiteral("box too large"), &err)) << err.toStdString();
    EXPECT_EQ(svc->reviewStatus(*annotations->get(a)), AnnotationReviewStatus::Disputed);
    EXPECT_FALSE(svc->approve(rev1, imageId, &err));
    EXPECT_NE(err.indexOf(QStringLiteral("disputed")), -1);
    ASSERT_EQ(svc->disagreements().size(), 1);
    EXPECT_EQ(svc->disagreements()[0].status, AnnotationReviewStatus::Disputed);
}

TEST_F(ReviewFixture, RawSqlCannotStoreRejectionWithoutReason)
{
    const qint64 a = annotate(ann1, imageId);
    QSqlQuery q(project.database().handle());
    EXPECT_FALSE(
        q.exec(QStringLiteral("INSERT INTO reviews (annotation_id, annotation_revision, decision, reviewer, comment, created_at) "
                              "VALUES (%1, 1, 'rejected', 'rev1', '  ', 'now')")
                   .arg(a)));
}

TEST_F(ReviewFixture, AdjudicationUpholdsAndAllowsApproval)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Rejected, QStringLiteral("disagree"), nullptr));
    QString err;
    EXPECT_FALSE(svc->adjudicate(rev1, a, true, QStringLiteral("x"), &err));
    EXPECT_FALSE(svc->adjudicate(ann1, a, true, QStringLiteral("x"), &err));
    EXPECT_FALSE(svc->adjudicate(adj, a, true, QString(), &err));
    ASSERT_TRUE(svc->adjudicate(adj, a, true, QStringLiteral("annotation is correct"), &err)) << err.toStdString();
    EXPECT_EQ(svc->reviewStatus(*annotations->get(a)), AnnotationReviewStatus::AdjudicatedAccepted);
    EXPECT_TRUE(svc->actionsFor(rev1, imageId).canApprove);
    ASSERT_TRUE(svc->approve(rev1, imageId, &err)) << err.toStdString();
    EXPECT_EQ(svc->referenceLabels(imageId).size(), 1);
    EXPECT_FALSE(svc->adjudicate(adj, a, false, QStringLiteral("late"), &err));
}

TEST_F(ReviewFixture, AdjudicationCanExcludeAnnotationFromReferenceLabels)
{
    const qint64 a = annotate(ann1, imageId, 0.1);
    const qint64 b = annotate(ann1, imageId, 0.4);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Rejected, QStringLiteral("not a lesion"), nullptr));
    ASSERT_TRUE(svc->decide(rev1, b, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->adjudicate(adj, a, false, QStringLiteral("agree with reviewer"), nullptr));
    QString err;
    ASSERT_TRUE(svc->approve(rev1, imageId, &err)) << err.toStdString();
    const auto labels = svc->referenceLabels(imageId);
    ASSERT_EQ(labels.size(), 1);
    EXPECT_EQ(labels[0].id, b);
}

TEST_F(ReviewFixture, ReviewerWhoRejectedCannotAdjudicateOwnRejection)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(adj, a, ReviewDecision::Rejected, QStringLiteral("no"), nullptr));
    QString err;
    EXPECT_FALSE(svc->adjudicate(adj, a, true, QStringLiteral("changed my mind"), &err));
    EXPECT_NE(err.indexOf(QStringLiteral("rejected")), -1);
    EXPECT_TRUE(svc->adjudicate(admin, a, true, QStringLiteral("admin decision"), &err)) << err.toStdString();
}

TEST_F(ReviewFixture, ReviewerEditCreatesRevisionAndEditedDecision)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    Annotation edit = *annotations->get(a);
    edit.geometry = BoundingBox{0.3, 0.3, 0.2, 0.2};
    QString err;
    EXPECT_FALSE(svc->editAsReviewer(ann1, edit, QString(), &err));
    ASSERT_TRUE(svc->editAsReviewer(rev1, edit, QStringLiteral("tightened box"), &err)) << err.toStdString();
    const auto now = annotations->get(a);
    EXPECT_EQ(now->revision, 2);
    EXPECT_EQ(now->annotator, ann1.username);
    EXPECT_EQ(annotations->history(a).last().changedBy, QStringLiteral("rev1"));
    EXPECT_EQ(svc->reviewStatus(*now), AnnotationReviewStatus::AcceptedWithEdits);
    EXPECT_EQ(svc->disagreements().size(), 1);
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::InReview);
    EXPECT_TRUE(svc->approve(rev1, imageId, &err)) << err.toStdString();
}

TEST_F(ReviewFixture, ReturnRequiresCommentAndReopensAnnotationPhase)
{
    const qint64 a = annotate(ann1, imageId, 0.1);
    const qint64 b = annotate(ann1, imageId, 0.4);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->decide(rev1, b, ReviewDecision::Rejected, QStringLiteral("wrong tooth"), nullptr));
    QString err;
    EXPECT_FALSE(svc->returnToAnnotator(rev1, imageId, QString(), &err));
    EXPECT_FALSE(svc->returnToAnnotator(ann1, imageId, QStringLiteral("x"), &err));
    ASSERT_TRUE(svc->returnToAnnotator(rev1, imageId, QStringLiteral("please fix annotation 2"), &err)) << err.toStdString();
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::Returned);
    EXPECT_EQ(svc->actionsFor(ann1, imageId).editMode, EditMode::Annotate);
    EXPECT_EQ(svc->actionsFor(rev1, imageId).editMode, EditMode::None);

    Annotation fix = *annotations->get(b);
    fix.toothFdi = 36;
    ASSERT_TRUE(annotations->update(fix, fix.revision, ann1.username, &err)) << err.toStdString();
    EXPECT_EQ(svc->reviewStatus(*annotations->get(a)), AnnotationReviewStatus::Accepted);
    EXPECT_EQ(svc->reviewStatus(*annotations->get(b)), AnnotationReviewStatus::Pending);

    submitAs(ann1, imageId);
    EXPECT_FALSE(svc->actionsFor(rev1, imageId).canApprove);
    ASSERT_TRUE(svc->decide(rev1, b, ReviewDecision::Accepted, QString(), nullptr));
    EXPECT_TRUE(svc->approve(rev1, imageId, &err)) << err.toStdString();
}

TEST_F(ReviewFixture, DecisionsGoStaleWhenAnnotationChangesAfterReview)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->returnToAnnotator(rev1, imageId, QStringLiteral("recheck"), nullptr));
    Annotation edit = *annotations->get(a);
    edit.notes = QStringLiteral("changed");
    ASSERT_TRUE(annotations->update(edit, edit.revision, ann1.username, nullptr));
    EXPECT_EQ(svc->reviewStatus(*annotations->get(a)), AnnotationReviewStatus::Pending);
    EXPECT_EQ(svc->history(a).size(), 1);
}

TEST_F(ReviewFixture, ApprovedImageIsLockedInCodeAndDatabase)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->approve(rev1, imageId, nullptr));

    QString err;
    EXPECT_FALSE(svc->checkAnnotatorEdit(ann1, imageId, &err));
    EXPECT_NE(err.indexOf(QStringLiteral("locked")), -1);
    EXPECT_EQ(svc->actionsFor(admin, imageId).editMode, EditMode::None);

    Annotation edit = *annotations->get(a);
    edit.notes = QStringLiteral("sneaky");
    EXPECT_FALSE(annotations->update(edit, edit.revision, QStringLiteral("x"), &err));
    EXPECT_NE(err.indexOf(QStringLiteral("locked")), -1);
    Annotation fresh;
    fresh.imageId = imageId;
    fresh.annotator = ann1.username;
    fresh.geometry = BoundingBox{0.5, 0.5, 0.1, 0.1};
    EXPECT_FALSE(annotations->create(fresh, &err).has_value());
    EXPECT_FALSE(annotations->remove(a, edit.revision, QStringLiteral("x"), &err));
    EXPECT_FALSE(annotations->setToothStatus(imageId, 18, ToothStatus::Missing, QStringLiteral("x"), &err));

    QSqlQuery q(project.database().handle());
    EXPECT_FALSE(q.exec(QStringLiteral("UPDATE annotations SET notes = 'raw' WHERE id = %1").arg(a)));
    EXPECT_EQ(annotations->get(a)->revision, 1);
}

TEST_F(ReviewFixture, ReopenNeedsSeniorRoleAndReasonThenUnlocks)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->approve(rev1, imageId, nullptr));
    QString err;
    EXPECT_FALSE(svc->reopen(rev1, imageId, QStringLiteral("x"), &err));
    EXPECT_FALSE(svc->reopen(ann1, imageId, QStringLiteral("x"), &err));
    EXPECT_FALSE(svc->reopen(adj, imageId, QString(), &err));
    ASSERT_TRUE(svc->reopen(adj, imageId, QStringLiteral("found an error"), &err)) << err.toStdString();
    EXPECT_EQ(svc->workflow(imageId).status, WorkflowStatus::Returned);
    EXPECT_FALSE(svc->workflow(imageId).approvedBy.has_value());
    EXPECT_TRUE(svc->referenceLabels(imageId).isEmpty());
    EXPECT_EQ(svc->actionsFor(ann1, imageId).editMode, EditMode::Annotate);
    Annotation edit = *annotations->get(a);
    edit.notes = QStringLiteral("fixed");
    EXPECT_TRUE(annotations->update(edit, edit.revision, ann1.username, &err)) << err.toStdString();
}

TEST_F(ReviewFixture, AuditTrailRecordsWorkflowActions)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    ASSERT_TRUE(svc->approve(rev1, imageId, nullptr));
    QSqlQuery q(project.database().handle());
    ASSERT_TRUE(q.exec(QStringLiteral("SELECT action, actor FROM audit_log WHERE entity IN ('image','annotation') AND action IN "
                                      "('submit','review_accepted','start_review','approve') ORDER BY id")));
    QStringList seen;
    while (q.next())
        seen << q.value(0).toString() + QLatin1Char(':') + q.value(1).toString();
    EXPECT_TRUE(seen.contains(QStringLiteral("submit:ann1")));
    EXPECT_TRUE(seen.contains(QStringLiteral("review_accepted:rev1")));
    EXPECT_TRUE(seen.contains(QStringLiteral("approve:rev1")));
}

TEST_F(ReviewFixture, ReviewsRevisionsAndAuditLogAreAppendOnly)
{
    const qint64 a = annotate(ann1, imageId);
    submitAs(ann1, imageId);
    ASSERT_TRUE(svc->decide(rev1, a, ReviewDecision::Accepted, QString(), nullptr));
    QSqlQuery q(project.database().handle());
    EXPECT_FALSE(q.exec(QStringLiteral("UPDATE reviews SET comment = 'edited'")));
    EXPECT_FALSE(q.exec(QStringLiteral("DELETE FROM reviews")));
    EXPECT_FALSE(q.exec(QStringLiteral("UPDATE annotation_revisions SET changed_by = 'x'")));
    EXPECT_FALSE(q.exec(QStringLiteral("DELETE FROM annotation_revisions")));
    EXPECT_FALSE(q.exec(QStringLiteral("UPDATE audit_log SET actor = 'x'")));
    EXPECT_FALSE(q.exec(QStringLiteral("DELETE FROM audit_log")));
}

TEST_F(ReviewFixture, WorkflowsMapAndPersistenceAcrossReopen)
{
    annotate(ann1, imageId);
    ASSERT_TRUE(svc->assign(admin, imageId, ann1.id, rev1.id, nullptr));
    submitAs(ann1, imageId);
    const QString root = project.rootPath();
    EXPECT_EQ(svc->workflows().size(), 1);
    annotations.reset();
    reviewRepo.reset();
    svc.reset();
    project.close();
    app::ProjectService reopened;
    ASSERT_TRUE(reopened.open(root, nullptr));
    infra::AnnotationRepository ar(reopened.database());
    infra::ReviewRepository rr(reopened.database());
    app::ReviewService again(rr, ar);
    EXPECT_EQ(again.workflow(imageId).status, WorkflowStatus::Submitted);
    EXPECT_EQ(again.users().size(), 6);
}

TEST_F(ReviewFixture, AnnotationServiceGuardBlocksEditsAndKeepsUndoStackIntact)
{
    app::AnnotationService service(*annotations, ann1.username);
    service.setEditGuard([this](qint64 image, QString* reason) { return svc->checkAnnotatorEdit(ann1, image, reason); });
    Annotation a;
    a.imageId = imageId;
    a.geometry = BoundingBox{0.1, 0.1, 0.1, 0.1};
    QString err;
    const auto id = service.create(a, &err);
    ASSERT_TRUE(id.has_value()) << err.toStdString();
    submitAs(ann1, imageId);
    EXPECT_FALSE(service.create(a, &err).has_value());
    EXPECT_FALSE(err.isEmpty());
    Annotation edit = *annotations->get(*id);
    EXPECT_FALSE(service.update(edit, &err));
    EXPECT_FALSE(service.remove(*id, &err));
    EXPECT_TRUE(service.canUndo());
    EXPECT_FALSE(service.undo(&err));
    EXPECT_EQ(annotations->forImage(imageId).size(), 1);
    EXPECT_TRUE(service.canUndo());
}
