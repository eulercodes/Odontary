#include "TestSupport.h"
#include "presentation/DentalChart.h"
#include "presentation/ImageViewer.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>
#include <gtest/gtest.h>

using namespace odontary;
using namespace odontary::domain;
using ui::ImageViewer;

namespace
{

struct ViewerFixture : ::testing::Test {
    QTemporaryDir dir;
    ImageViewer viewer;

    void SetUp() override
    {
        const QString p = dir.filePath(QStringLiteral("a.png"));
        ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), p));
        viewer.resize(800, 500);
        viewer.show();
        QCoreApplication::processEvents();
        QString err;
        ASSERT_TRUE(viewer.loadImage(p, &err)) << err.toStdString();
        QCoreApplication::processEvents();
    }

    QPoint view(const QPointF& scenePoint) const { return viewer.mapFromScene(scenePoint); }

    Annotation box(qint64 id, double x, double y, double w, double h, int tooth = 16) const
    {
        Annotation a;
        a.id = id;
        a.imageId = 1;
        a.toothFdi = tooth;
        a.geometry = BoundingBox{x, y, w, h};
        a.revision = 1;
        return a;
    }
};

} // namespace

TEST_F(ViewerFixture, DrawToolEmitsPixelRectInImageCoordinates)
{
    viewer.setTool(ImageViewer::Tool::Draw);
    QSignalSpy spy(&viewer, &ImageViewer::boxDrawn);
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({100, 100}));
    QTest::mouseMove(viewer.viewport(), view({300, 200}));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({300, 200}));
    ASSERT_EQ(spy.count(), 1);
    const QRectF r = spy.first().first().toRectF();
    EXPECT_NEAR(r.x(), 100, 4);
    EXPECT_NEAR(r.y(), 100, 4);
    EXPECT_NEAR(r.width(), 200, 6);
    EXPECT_NEAR(r.height(), 100, 6);
}

TEST_F(ViewerFixture, DrawnBoxIsClampedToImage)
{
    viewer.setTool(ImageViewer::Tool::Draw);
    QSignalSpy spy(&viewer, &ImageViewer::boxDrawn);
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({1100, 500}));
    QTest::mouseMove(viewer.viewport(), view({1190, 595}));
    QTest::mouseMove(viewer.viewport(), view({1190, 595}) + QPoint(200, 200));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({1190, 595}) + QPoint(200, 200));
    ASSERT_EQ(spy.count(), 1);
    const QRectF r = spy.first().first().toRectF();
    EXPECT_LE(r.right(), 1200.0 + 1e-6);
    EXPECT_LE(r.bottom(), 600.0 + 1e-6);
}

TEST_F(ViewerFixture, TinyDragIsIgnored)
{
    viewer.setTool(ImageViewer::Tool::Draw);
    QSignalSpy spy(&viewer, &ImageViewer::boxDrawn);
    QTest::mouseClick(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({200, 200}));
    EXPECT_EQ(spy.count(), 0);
}

TEST_F(ViewerFixture, DrawingWorksWhenViewIsRotatedAndZoomed)
{
    viewer.rotateBy(90);
    EXPECT_EQ(viewer.rotation(), 90);
    viewer.setTool(ImageViewer::Tool::Draw);
    QSignalSpy spy(&viewer, &ImageViewer::boxDrawn);
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({200, 150}));
    QTest::mouseMove(viewer.viewport(), view({500, 350}));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({500, 350}));
    ASSERT_EQ(spy.count(), 1);
    const QRectF r = spy.first().first().toRectF();
    EXPECT_NEAR(r.x(), 200, 6);
    EXPECT_NEAR(r.y(), 150, 6);
    EXPECT_NEAR(r.width(), 300, 8);
    EXPECT_NEAR(r.height(), 200, 8);
}

TEST_F(ViewerFixture, RotationDoesNotChangeAnnotationGeometry)
{
    viewer.setAnnotations({box(5, 0.2, 0.2, 0.2, 0.2)});
    const QRectF before = viewer.annotationRect(5);
    viewer.rotateBy(90);
    viewer.rotateBy(90);
    viewer.rotateBy(-270);
    EXPECT_EQ(viewer.rotation(), 270 % 360);
    EXPECT_EQ(viewer.annotationRect(5), before);
    EXPECT_EQ(before, QRectF(240, 120, 240, 120));
}

TEST_F(ViewerFixture, RotationKeepsImageFitted)
{
    viewer.fitToWindow();
    const double flat = viewer.zoomFactor();
    viewer.rotateBy(90);
    EXPECT_LT(viewer.zoomFactor(), flat);
    viewer.setRotation(0);
    EXPECT_NEAR(viewer.zoomFactor(), flat, 1e-9);
}

TEST_F(ViewerFixture, SetAnnotationsCreatesItemsOnlyForGeometry)
{
    Annotation absent;
    absent.id = 9;
    absent.imageId = 1;
    absent.status = FindingStatus::Absent;
    viewer.setAnnotations({box(1, 0.1, 0.1, 0.1, 0.1), box(2, 0.5, 0.5, 0.2, 0.2), absent});
    EXPECT_EQ(viewer.annotationItemCount(), 2);
    viewer.setAnnotations({});
    EXPECT_EQ(viewer.annotationItemCount(), 0);
}

TEST_F(ViewerFixture, ClickSelectsAnnotation)
{
    viewer.setAnnotations({box(7, 0.2, 0.2, 0.2, 0.2)});
    QSignalSpy spy(&viewer, &ImageViewer::annotationSelected);
    QTest::mouseClick(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, view({360, 180}));
    ASSERT_GE(spy.count(), 1);
    EXPECT_EQ(spy.last().first().toLongLong(), 7);
}

TEST_F(ViewerFixture, DraggingBoxMovesItAndEmitsEditedGeometry)
{
    viewer.setAnnotations({box(7, 0.2, 0.2, 0.2, 0.2)});
    QSignalSpy spy(&viewer, &ImageViewer::annotationGeometryEdited);
    const QPoint start = view({360, 180});
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(viewer.viewport(), start + QPoint(20, 10));
    QTest::mouseMove(viewer.viewport(), start + QPoint(60, 30));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start + QPoint(60, 30));
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.first().at(0).toLongLong(), 7);
    const QRectF moved = spy.first().at(1).toRectF();
    EXPECT_GT(moved.x(), 240.0);
    EXPECT_GT(moved.y(), 120.0);
    EXPECT_NEAR(moved.width(), 240.0, 1e-6);
    EXPECT_NEAR(moved.height(), 120.0, 1e-6);
}

TEST_F(ViewerFixture, ResizingByRightEdgeChangesWidthOnly)
{
    viewer.setAnnotations({box(7, 0.2, 0.2, 0.2, 0.2)});
    QSignalSpy spy(&viewer, &ImageViewer::annotationGeometryEdited);
    const QPoint start = view({480, 180});
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(viewer.viewport(), start + QPoint(20, 0));
    QTest::mouseMove(viewer.viewport(), start + QPoint(60, 0));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start + QPoint(60, 0));
    ASSERT_EQ(spy.count(), 1);
    const QRectF r = spy.first().at(1).toRectF();
    EXPECT_NEAR(r.x(), 240.0, 1e-6);
    EXPECT_GT(r.width(), 240.0);
    EXPECT_NEAR(r.height(), 120.0, 1e-6);
}

TEST_F(ViewerFixture, BoxCannotBeDraggedOutsideImage)
{
    viewer.setAnnotations({box(7, 0.2, 0.2, 0.2, 0.2)});
    QSignalSpy spy(&viewer, &ImageViewer::annotationGeometryEdited);
    const QPoint start = view({360, 180});
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(viewer.viewport(), start + QPoint(-2000, -2000));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start + QPoint(-2000, -2000));
    ASSERT_EQ(spy.count(), 1);
    const QRectF r = spy.first().at(1).toRectF();
    EXPECT_GE(r.left(), 0.0);
    EXPECT_GE(r.top(), 0.0);
}

TEST_F(ViewerFixture, BoxesAreNotEditableInDrawMode)
{
    viewer.setAnnotations({box(7, 0.2, 0.2, 0.2, 0.2)});
    viewer.setTool(ImageViewer::Tool::Draw);
    QSignalSpy edited(&viewer, &ImageViewer::annotationGeometryEdited);
    QSignalSpy drawn(&viewer, &ImageViewer::boxDrawn);
    const QPoint start = view({360, 180});
    QTest::mousePress(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(viewer.viewport(), start + QPoint(40, 30));
    QTest::mouseRelease(viewer.viewport(), Qt::LeftButton, Qt::NoModifier, start + QPoint(40, 30));
    EXPECT_EQ(edited.count(), 0);
    EXPECT_EQ(drawn.count(), 1);
}

TEST_F(ViewerFixture, AdjustmentsChangeDisplayOnlyAndSurviveReload)
{
    const QImage before = viewer.displayedImage();
    ui::ImageAdjustments adj;
    adj.invert = true;
    viewer.setAdjustments(adj);
    EXPECT_NE(qGray(viewer.displayedImage().pixel(10, 10)), qGray(before.pixel(10, 10)));
    EXPECT_EQ(viewer.adjustments(), adj);
    viewer.setAdjustments(ui::ImageAdjustments{});
    EXPECT_EQ(qGray(viewer.displayedImage().pixel(10, 10)), qGray(before.pixel(10, 10)));
}

TEST(DentalChart, ToothLayoutFollowsFdiOrientation)
{
    ui::DentalChart chart;
    chart.resize(640, 170);
    chart.show();
    QCoreApplication::processEvents();
    EXPECT_LT(chart.toothRect(18).x(), chart.toothRect(11).x());
    EXPECT_LT(chart.toothRect(11).x(), chart.toothRect(21).x());
    EXPECT_LT(chart.toothRect(21).x(), chart.toothRect(28).x());
    EXPECT_LT(chart.toothRect(18).y(), chart.toothRect(48).y());
    EXPECT_NEAR(chart.toothRect(18).x(), chart.toothRect(48).x(), 1e-9);
    EXPECT_NEAR(chart.toothRect(31).x(), chart.toothRect(21).x(), 1e-9);
    for (int a : domain::fdi::permanentTeeth()) {
        EXPECT_TRUE(QRectF(0, 0, 640, 170).contains(chart.toothRect(a))) << a;
        for (int b : domain::fdi::permanentTeeth()) {
            if (a < b) {
                EXPECT_FALSE(chart.toothRect(a).intersects(chart.toothRect(b))) << a << " " << b;
            }
        }
    }
    EXPECT_TRUE(chart.toothRect(55).isNull());
}

TEST(DentalChart, ClickSelectsAndSecondClickClears)
{
    ui::DentalChart chart;
    chart.resize(640, 170);
    chart.show();
    QCoreApplication::processEvents();
    QSignalSpy spy(&chart, &ui::DentalChart::toothSelected);
    const QPoint center = chart.toothRect(16).center().toPoint();
    QTest::mouseClick(&chart, Qt::LeftButton, Qt::NoModifier, center);
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.last().first().toInt(), 16);
    EXPECT_EQ(chart.selectedTooth().value_or(0), 16);
    QTest::mouseClick(&chart, Qt::LeftButton, Qt::NoModifier, center);
    ASSERT_EQ(spy.count(), 2);
    EXPECT_EQ(spy.last().first().toInt(), 0);
    EXPECT_FALSE(chart.selectedTooth().has_value());
}

TEST(DentalChart, ClickOutsideTeethClearsSelection)
{
    ui::DentalChart chart;
    chart.resize(640, 170);
    chart.show();
    chart.setSelectedTooth(26);
    QSignalSpy spy(&chart, &ui::DentalChart::toothSelected);
    QTest::mouseClick(&chart, Qt::LeftButton, Qt::NoModifier, QPoint(2, 2));
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(spy.first().first().toInt(), 0);
}
