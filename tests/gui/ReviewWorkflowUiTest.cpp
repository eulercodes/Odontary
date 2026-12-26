#include "TestSupport.h"
#include "presentation/AnnotationPanel.h"
#include "presentation/DisagreementsDialog.h"
#include "presentation/ImageViewer.h"
#include "presentation/MainWindow.h"
#include "presentation/ReviewPanel.h"

#include <QAction>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;

namespace
{

struct ReviewUiFixture : ::testing::Test {
    QTemporaryDir dir;
    ui::MainWindow window;
    qint64 imageId = 0;

    ui::ImageViewer* viewer() { return window.findChild<ui::ImageViewer*>(QStringLiteral("imageViewer")); }
    QTableView* imageTable() { return window.findChild<QTableView*>(QStringLiteral("imageTable")); }
    ui::AnnotationPanel* panel() { return window.findChild<ui::AnnotationPanel*>(QStringLiteral("annotationPanel")); }
    QPushButton* button(const char* name) { return window.findChild<QPushButton*>(QLatin1String(name)); }
    QAction* action(const char* name) { return window.findChild<QAction*>(QLatin1String(name)); }
    QPlainTextEdit* comment() { return window.findChild<QPlainTextEdit*>(QStringLiteral("reviewComment")); }
    QPlainTextEdit* history() { return window.findChild<QPlainTextEdit*>(QStringLiteral("reviewHistory")); }
    app::ReviewService& review() { return *window.reviewService(); }
    domain::User user(const char* name) { return review().userByName(QLatin1String(name)).value(); }

    void SetUp() override
    {
        window.setModalDialogsEnabled(false);
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), dir.filePath(QStringLiteral("src/a.png"))));
        window.show();
        ASSERT_TRUE(window.createProject(dir.path(), QStringLiteral("P")));
        window.importPaths({dir.filePath(QStringLiteral("src"))}, false);
        imageTable()->setCurrentIndex(imageTable()->model()->index(0, 0));
        ASSERT_TRUE(viewer()->hasImage());
        imageId = window.project().listImages().first().id;
        const domain::User admin = *window.currentUser();
        ASSERT_EQ(admin.username, QStringLiteral("local-user"));
        for (auto [name, role] : {std::pair{"ann1", Role::Annotator}, std::pair{"ann2", Role::Annotator},
                                  std::pair{"rev1", Role::Reviewer}, std::pair{"adj1", Role::Adjudicator}}) {
            QString err;
            ASSERT_TRUE(review().createUser(admin, QLatin1String(name), QLatin1String(name), role, &err).has_value())
                << err.toStdString();
        }
    }

    infra::AnnotationRepository repo() { return infra::AnnotationRepository(window.project().database()); }
    QVector<Annotation> stored()
    {
        auto r = repo();
        return r.forImage(imageId);
    }
    void draw(double x = 100) { emit viewer() -> boxDrawn(QRectF(x, 100, 100, 100)); }
    void select(qint64 id) { emit panel() -> annotationSelected(id); }
    void click(const char* name)
    {
        ASSERT_NE(button(name), nullptr);
        button(name)->click();
    }
    QString workflowCell()
    {
        auto* model = qobject_cast<QStandardItemModel*>(imageTable()->model());
        return model->item(0, 5)->text();
    }

    qint64 submitted(const char* annotator = "ann1")
    {
        EXPECT_TRUE(window.signIn(QLatin1String(annotator)));
        draw();
        const qint64 id = stored().first().id;
        click("submitButton");
        return id;
    }
};

} // namespace

TEST_F(ReviewUiFixture, SignInSwitchesIdentityAndShowsItInStatusBar)
{
    EXPECT_FALSE(window.signIn(QStringLiteral("nobody")));
    EXPECT_EQ(window.currentUser()->username, QStringLiteral("local-user"));
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    EXPECT_EQ(window.currentUser()->username, QStringLiteral("rev1"));
    EXPECT_NE(window.findChild<QLabel*>(QStringLiteral("statusUser"))->text().indexOf(QStringLiteral("rev1")), -1);
}

TEST_F(ReviewUiFixture, AnnotationsAreAttributedToTheSignedInUser)
{
    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    draw();
    ASSERT_EQ(stored().size(), 1);
    EXPECT_EQ(stored().first().annotator, QStringLiteral("ann1"));
    ASSERT_TRUE(window.signIn(QStringLiteral("local-user")));
    draw(300);
    EXPECT_EQ(stored().last().annotator, QStringLiteral("local-user"));
}

TEST_F(ReviewUiFixture, ReviewerCannotDrawOrMarkFindings)
{
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    EXPECT_FALSE(action("actionDrawTool")->isEnabled());
    draw();
    EXPECT_TRUE(stored().isEmpty());
    EXPECT_FALSE(window.lastError().isEmpty());
}

TEST_F(ReviewUiFixture, SubmitLocksAnnotatorAndUpdatesWorkflowColumn)
{
    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    EXPECT_FALSE(button("submitButton")->isEnabled());
    draw();
    EXPECT_TRUE(button("submitButton")->isEnabled());
    click("submitButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Submitted);
    EXPECT_EQ(workflowCell(), QStringLiteral("Submitted · ann1"));
    EXPECT_FALSE(action("actionDrawTool")->isEnabled());
    EXPECT_FALSE(action("actionUndo")->isEnabled());
    draw(400);
    EXPECT_EQ(stored().size(), 1);
    EXPECT_NE(window.lastError().indexOf(QStringLiteral("awaiting review")), -1);
    EXPECT_FALSE(button("submitButton")->isEnabled());
}

TEST_F(ReviewUiFixture, UnassignedAnnotatorCannotEditAssignedImage)
{
    const domain::User admin = *window.currentUser();
    ASSERT_TRUE(review().assign(admin, imageId, user("ann1").id, user("rev1").id, nullptr));
    ASSERT_TRUE(window.signIn(QStringLiteral("ann2")));
    draw();
    EXPECT_TRUE(stored().isEmpty());
    EXPECT_NE(window.lastError().indexOf(QStringLiteral("assigned")), -1);
    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    draw();
    EXPECT_EQ(stored().size(), 1);
}

TEST_F(ReviewUiFixture, OnlyIndependentReviewerGetsReviewButtons)
{
    const qint64 id = submitted();
    for (const char* who : {"ann1", "ann2"}) {
        ASSERT_TRUE(window.signIn(QLatin1String(who)));
        select(id);
        EXPECT_FALSE(button("acceptButton")->isEnabled()) << who;
        EXPECT_FALSE(button("approveButton")->isEnabled()) << who;
    }
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(0);
    EXPECT_FALSE(button("acceptButton")->isEnabled());
    select(id);
    EXPECT_TRUE(button("acceptButton")->isEnabled());
    EXPECT_TRUE(button("rejectButton")->isEnabled());
    EXPECT_FALSE(button("approveButton")->isEnabled());
    EXPECT_FALSE(button("upholdButton")->isEnabled());
}

TEST_F(ReviewUiFixture, AcceptThenApproveLocksImageAndShowsStatus)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    click("acceptButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::InReview);
    EXPECT_EQ(review().reviewStatus(*repo().get(id)), AnnotationReviewStatus::Accepted);
    EXPECT_TRUE(button("approveButton")->isEnabled());
    click("approveButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Approved);
    EXPECT_EQ(workflowCell(), QStringLiteral("Approved · ann1"));
    EXPECT_EQ(review().referenceLabels(imageId).size(), 1);

    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    draw(500);
    EXPECT_EQ(stored().size(), 1);
    EXPECT_NE(window.lastError().indexOf(QStringLiteral("locked")), -1);
    EXPECT_FALSE(action("actionDeleteAnnotation")->isEnabled());
    EXPECT_NE(history()->toPlainText().indexOf(QStringLiteral("rev1")), -1);
}

TEST_F(ReviewUiFixture, RejectNeedsReasonThenAdjudicationResolvesDispute)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    click("rejectButton");
    EXPECT_NE(window.lastError().indexOf(QStringLiteral("reason")), -1);
    EXPECT_EQ(review().reviewStatus(*repo().get(id)), AnnotationReviewStatus::Pending);

    comment()->setPlainText(QStringLiteral("box does not cover the lesion"));
    click("rejectButton");
    EXPECT_EQ(review().reviewStatus(*repo().get(id)), AnnotationReviewStatus::Disputed);
    EXPECT_TRUE(comment()->toPlainText().isEmpty());
    EXPECT_FALSE(button("approveButton")->isEnabled());
    EXPECT_FALSE(button("upholdButton")->isEnabled());
    EXPECT_NE(history()->toPlainText().indexOf(QStringLiteral("does not cover")), -1);

    ASSERT_TRUE(window.signIn(QStringLiteral("adj1")));
    select(id);
    EXPECT_TRUE(button("upholdButton")->isEnabled());
    click("upholdButton");
    EXPECT_NE(window.lastError().indexOf(QStringLiteral("reason")), -1);
    comment()->setPlainText(QStringLiteral("annotation is acceptable"));
    click("upholdButton");
    EXPECT_EQ(review().reviewStatus(*repo().get(id)), AnnotationReviewStatus::AdjudicatedAccepted);

    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    EXPECT_TRUE(button("approveButton")->isEnabled());
    click("approveButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Approved);
}

TEST_F(ReviewUiFixture, ReviewerEditsThroughPanelAreRecordedAsReviewerEdits)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    Annotation edited = *repo().get(id);
    edited.category = DiseaseCategory::PeriapicalLesion;
    emit panel() -> applyRequested(edited);
    const auto after = repo().get(id);
    EXPECT_EQ(after->category, DiseaseCategory::PeriapicalLesion);
    EXPECT_EQ(after->revision, 2);
    EXPECT_EQ(after->annotator, QStringLiteral("ann1"));
    EXPECT_EQ(repo().history(id).last().changedBy, QStringLiteral("rev1"));
    EXPECT_EQ(review().reviewStatus(*after), AnnotationReviewStatus::AcceptedWithEdits);
}

TEST_F(ReviewUiFixture, ReviewerBoxAdjustmentFromViewerIsARevieweredit)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    emit viewer() -> annotationGeometryEdited(id, QRectF(200, 200, 120, 120));
    EXPECT_EQ(repo().get(id)->revision, 2);
    EXPECT_EQ(review().reviewStatus(*repo().get(id)), AnnotationReviewStatus::AcceptedWithEdits);
    EXPECT_EQ(review().disagreements().size(), 1);
}

TEST_F(ReviewUiFixture, AnnotatorCannotMoveBoxesAfterSubmission)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    emit viewer() -> annotationGeometryEdited(id, QRectF(200, 200, 120, 120));
    EXPECT_EQ(repo().get(id)->revision, 1);
    EXPECT_FALSE(window.lastError().isEmpty());
}

TEST_F(ReviewUiFixture, ReturnToAnnotatorRequiresCommentThenAnnotatorCanFix)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    click("returnButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Submitted);
    comment()->setPlainText(QStringLiteral("please re-check the tooth number"));
    click("returnButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Returned);

    ASSERT_TRUE(window.signIn(QStringLiteral("ann1")));
    EXPECT_TRUE(action("actionDrawTool")->isEnabled());
    Annotation fix = *repo().get(id);
    fix.toothFdi = 26;
    emit panel() -> applyRequested(fix);
    EXPECT_EQ(repo().get(id)->toothFdi.value_or(0), 26);
    click("submitButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Submitted);
}

TEST_F(ReviewUiFixture, ReopenNeedsAdjudicatorAndReason)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    click("acceptButton");
    click("approveButton");
    EXPECT_FALSE(button("reopenButton")->isEnabled());
    ASSERT_TRUE(window.signIn(QStringLiteral("adj1")));
    EXPECT_TRUE(button("reopenButton")->isEnabled());
    click("reopenButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Approved);
    comment()->setPlainText(QStringLiteral("labeling error found"));
    click("reopenButton");
    EXPECT_EQ(review().workflow(imageId).status, WorkflowStatus::Returned);
    EXPECT_EQ(workflowCell(), QStringLiteral("Returned · ann1"));
}

TEST_F(ReviewUiFixture, AnnotationListShowsReviewStatusColumn)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    click("acceptButton");
    auto* table = window.findChild<QTableView*>(QStringLiteral("annotationTable"));
    ASSERT_EQ(table->model()->rowCount(), 1);
    EXPECT_EQ(table->model()->data(table->model()->index(0, 5)).toString(), QStringLiteral("Accepted"));
}

TEST_F(ReviewUiFixture, SignInChoiceAndWorkflowPersistAcrossReopen)
{
    submitted();
    const QString root = window.project().rootPath();
    ui::MainWindow second;
    second.setModalDialogsEnabled(false);
    second.show();
    ASSERT_TRUE(second.openProject(root));
    ASSERT_TRUE(second.signIn(QStringLiteral("rev1")));
    EXPECT_EQ(second.reviewService()->workflow(imageId).status, WorkflowStatus::Submitted);
    EXPECT_EQ(second.reviewService()->users().size(), 5);
}

TEST_F(ReviewUiFixture, DisagreementsDialogListsDisputedAnnotations)
{
    const qint64 id = submitted();
    ASSERT_TRUE(window.signIn(QStringLiteral("rev1")));
    select(id);
    comment()->setPlainText(QStringLiteral("wrong region"));
    click("rejectButton");
    const auto entries = review().disagreements();
    ASSERT_EQ(entries.size(), 1);
    ui::DisagreementsDialog dialog(entries, [](qint64) { return QStringLiteral("a.png"); });
    auto* table = dialog.findChild<QTableWidget*>(QStringLiteral("disagreementsTable"));
    ASSERT_NE(table, nullptr);
    EXPECT_EQ(table->rowCount(), 1);
    EXPECT_EQ(table->item(0, 2)->text(), QStringLiteral("Disputed"));
    EXPECT_EQ(table->item(0, 5)->text(), QStringLiteral("wrong region"));
}
