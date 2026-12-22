#include "TestSupport.h"
#include "infrastructure/AnnotationRepository.h"
#include "presentation/AdjustmentsPanel.h"
#include "presentation/AnnotationPanel.h"
#include "presentation/DentalChart.h"
#include "presentation/ImageViewer.h"
#include "presentation/MainWindow.h"

#include <QAction>
#include <QTableView>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;

namespace
{

struct WindowFixture : ::testing::Test {
    QTemporaryDir dir;
    ui::MainWindow window;
    qint64 imageId = 0;

    ui::ImageViewer* viewer() { return window.findChild<ui::ImageViewer*>(QStringLiteral("imageViewer")); }
    QTableView* imageTable() { return window.findChild<QTableView*>(QStringLiteral("imageTable")); }
    QTableView* annotationTable() { return window.findChild<QTableView*>(QStringLiteral("annotationTable")); }
    ui::DentalChart* chart() { return window.findChild<ui::DentalChart*>(QStringLiteral("dentalChart")); }
    ui::AnnotationPanel* panel() { return window.findChild<ui::AnnotationPanel*>(QStringLiteral("annotationPanel")); }
    QAction* action(const char* name) { return window.findChild<QAction*>(QLatin1String(name)); }

    void SetUp() override
    {
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), dir.filePath(QStringLiteral("src/a.png"))));
        window.show();
        ASSERT_TRUE(window.createProject(dir.path(), QStringLiteral("P")));
        window.importPaths({dir.filePath(QStringLiteral("src"))}, false);
        imageTable()->setCurrentIndex(imageTable()->model()->index(0, 0));
        ASSERT_TRUE(viewer()->hasImage());
        imageId = window.project().listImages().first().id;
    }

    QVector<Annotation> stored()
    {
        infra::AnnotationRepository repo(window.project().database());
        return repo.forImage(imageId);
    }

    void draw(const QRectF& rect) { emit viewer() -> boxDrawn(rect); }
};

} // namespace

TEST_F(WindowFixture, DrawnBoxIsPersistedAndListed)
{
    draw(QRectF(120, 60, 240, 120));
    const auto annotations = stored();
    ASSERT_EQ(annotations.size(), 1);
    const Annotation& a = annotations.first();
    EXPECT_EQ(a.status, FindingStatus::Present);
    EXPECT_EQ(a.category, DiseaseCategory::Caries);
    EXPECT_EQ(a.annotator, app::ProjectService::localActor());
    EXPECT_EQ(std::get<BoundingBox>(*a.geometry), (BoundingBox{0.1, 0.1, 0.2, 0.2}));
    EXPECT_EQ(annotationTable()->model()->rowCount(), 1);
    EXPECT_EQ(viewer()->annotationItemCount(), 1);
    EXPECT_EQ(panel()->selectedId(), a.id);
}

TEST_F(WindowFixture, SelectedToothIsAssignedAndFiltersList)
{
    const QPoint center = chart()->toothRect(16).center().toPoint();
    QTest::mouseClick(chart(), Qt::LeftButton, Qt::NoModifier, center);
    ASSERT_EQ(chart()->selectedTooth().value_or(0), 16);
    draw(QRectF(100, 100, 100, 100));
    QTest::mouseClick(chart(), Qt::LeftButton, Qt::NoModifier, center);
    EXPECT_FALSE(chart()->selectedTooth().has_value());
    draw(QRectF(400, 100, 100, 100));
    ASSERT_EQ(stored().size(), 2);
    EXPECT_EQ(stored()[0].toothFdi.value_or(0), 16);
    EXPECT_FALSE(stored()[1].toothFdi.has_value());
    EXPECT_EQ(annotationTable()->model()->rowCount(), 2);

    QTest::mouseClick(chart(), Qt::LeftButton, Qt::NoModifier, center);
    EXPECT_EQ(annotationTable()->model()->rowCount(), 1);
    EXPECT_EQ(viewer()->annotationItemCount(), 2);
}

TEST_F(WindowFixture, UndoRedoActionsRestoreStateAndUpdateUi)
{
    QAction* undo = action("actionUndo");
    QAction* redo = action("actionRedo");
    ASSERT_NE(undo, nullptr);
    ASSERT_NE(redo, nullptr);
    EXPECT_FALSE(undo->isEnabled());
    draw(QRectF(100, 100, 100, 100));
    EXPECT_TRUE(undo->isEnabled());
    EXPECT_FALSE(redo->isEnabled());
    undo->trigger();
    EXPECT_TRUE(stored().isEmpty());
    EXPECT_EQ(annotationTable()->model()->rowCount(), 0);
    EXPECT_EQ(viewer()->annotationItemCount(), 0);
    EXPECT_TRUE(redo->isEnabled());
    redo->trigger();
    EXPECT_EQ(stored().size(), 1);
    EXPECT_EQ(viewer()->annotationItemCount(), 1);
}

TEST_F(WindowFixture, DeleteActionRemovesSelectedAndUndoRestores)
{
    draw(QRectF(100, 100, 100, 100));
    ASSERT_EQ(stored().size(), 1);
    action("actionDeleteAnnotation")->trigger();
    EXPECT_TRUE(stored().isEmpty());
    action("actionUndo")->trigger();
    EXPECT_EQ(stored().size(), 1);
}

TEST_F(WindowFixture, EditedGeometryFromViewerIsSavedWithNewRevision)
{
    draw(QRectF(100, 100, 100, 100));
    const qint64 id = stored().first().id;
    emit viewer() -> annotationGeometryEdited(id, QRectF(300, 200, 150, 90));
    const auto a = stored().first();
    EXPECT_EQ(a.revision, 2);
    EXPECT_EQ(std::get<BoundingBox>(*a.geometry), (BoundingBox{0.25, 200.0 / 600.0, 0.125, 0.15}));
    infra::AnnotationRepository repo(window.project().database());
    EXPECT_EQ(repo.history(id).size(), 2);
}

TEST_F(WindowFixture, PanelApplyUpdatesCategoryStatusToothAndNotes)
{
    draw(QRectF(100, 100, 100, 100));
    Annotation edited = stored().first();
    edited.category = DiseaseCategory::PeriapicalLesion;
    edited.status = FindingStatus::Uncertain;
    edited.toothFdi = 46;
    edited.confidence = Confidence::Medium;
    edited.notes = QStringLiteral("synthetic note");
    emit panel() -> applyRequested(edited);
    const Annotation a = stored().first();
    EXPECT_EQ(a.category, DiseaseCategory::PeriapicalLesion);
    EXPECT_EQ(a.status, FindingStatus::Uncertain);
    EXPECT_EQ(a.toothFdi.value_or(0), 46);
    EXPECT_EQ(a.quadrant.value_or(0), 4);
    EXPECT_EQ(a.confidence, Confidence::Medium);
    EXPECT_EQ(a.notes, QStringLiteral("synthetic note"));
}

TEST_F(WindowFixture, MarkAbsentStoresFindingWithoutRegion)
{
    emit panel() -> addWithoutRegionRequested(FindingStatus::Absent);
    const auto annotations = stored();
    ASSERT_EQ(annotations.size(), 1);
    EXPECT_EQ(annotations.first().status, FindingStatus::Absent);
    EXPECT_FALSE(annotations.first().geometry.has_value());
    EXPECT_EQ(viewer()->annotationItemCount(), 0);
    EXPECT_EQ(annotationTable()->model()->rowCount(), 1);
}

TEST_F(WindowFixture, ToothStatusRequestIsStored)
{
    emit chart() -> toothStatusRequested(18, ToothStatus::Missing);
    infra::AnnotationRepository repo(window.project().database());
    EXPECT_EQ(repo.toothStatuses(imageId).value(18), ToothStatus::Missing);
}

TEST_F(WindowFixture, AdjustmentsPanelDrivesViewer)
{
    auto* adjustments = window.findChild<ui::AdjustmentsPanel*>(QStringLiteral("adjustmentsPanel"));
    ASSERT_NE(adjustments, nullptr);
    ui::ImageAdjustments adj;
    adj.contrast = 30;
    adj.invert = true;
    emit adjustments->adjustmentsChanged(adj);
    EXPECT_EQ(viewer()->adjustments(), adj);
    emit adjustments->rotateRequested(90);
    EXPECT_EQ(viewer()->rotation(), 90);
    emit adjustments->resetRequested();
    EXPECT_EQ(viewer()->rotation(), 0);
}

TEST_F(WindowFixture, ToolActionsSwitchViewerTool)
{
    action("actionDrawTool")->trigger();
    EXPECT_EQ(viewer()->tool(), ui::ImageViewer::Tool::Draw);
    action("actionSelectTool")->trigger();
    EXPECT_EQ(viewer()->tool(), ui::ImageViewer::Tool::Select);
}

TEST_F(WindowFixture, AnnotationsSurviveReopeningTheProject)
{
    draw(QRectF(100, 100, 100, 100));
    emit chart() -> toothStatusRequested(26, ToothStatus::Uncertain);
    const QString root = window.project().rootPath();

    ui::MainWindow second;
    second.show();
    ASSERT_TRUE(second.openProject(root));
    auto* table = second.findChild<QTableView*>(QStringLiteral("imageTable"));
    table->setCurrentIndex(table->model()->index(0, 0));
    auto* annotations = second.findChild<QTableView*>(QStringLiteral("annotationTable"));
    EXPECT_EQ(annotations->model()->rowCount(), 1);
    EXPECT_EQ(second.findChild<ui::ImageViewer*>(QStringLiteral("imageViewer"))->annotationItemCount(), 1);
}

TEST_F(WindowFixture, ClosingProjectClearsAnnotationUi)
{
    draw(QRectF(100, 100, 100, 100));
    window.findChild<QAction*>(QStringLiteral("actionUndo"));
    for (QAction* a : window.findChildren<QAction*>())
        if (a->text() == QStringLiteral("&Close Project"))
            a->trigger();
    EXPECT_FALSE(window.project().isOpen());
    EXPECT_EQ(annotationTable()->model()->rowCount(), 0);
    EXPECT_EQ(viewer()->annotationItemCount(), 0);
    EXPECT_FALSE(action("actionUndo")->isEnabled());
}
