#include "TestSupport.h"
#include "presentation/MainWindow.h"
#include "presentation/ImageViewer.h"

#include <QStandardItemModel>
#include <QTableView>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;

TEST(MainWindow, CreatesProjectAndListsImportedImages)
{
    QTemporaryDir dir;
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 0), dir.filePath(QStringLiteral("src/a.png"))));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600, 1), dir.filePath(QStringLiteral("src/b.png"))));

    ui::MainWindow window;
    ASSERT_TRUE(window.createProject(dir.path(), QStringLiteral("GuiProject")));
    window.importPaths({dir.filePath(QStringLiteral("src"))}, false);

    auto* table = window.findChild<QTableView*>(QStringLiteral("imageTable"));
    ASSERT_NE(table, nullptr);
    EXPECT_EQ(table->model()->rowCount(), 2);
    EXPECT_EQ(window.windowTitle(), QStringLiteral("GuiProject — Odontary"));
}

TEST(MainWindow, SelectingRowDisplaysImage)
{
    QTemporaryDir dir;
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), dir.filePath(QStringLiteral("src/a.png"))));
    ui::MainWindow window;
    ASSERT_TRUE(window.createProject(dir.path(), QStringLiteral("P")));
    window.importPaths({dir.filePath(QStringLiteral("src"))}, false);

    auto* table = window.findChild<QTableView*>(QStringLiteral("imageTable"));
    auto* viewer = window.findChild<ui::ImageViewer*>(QStringLiteral("imageViewer"));
    ASSERT_NE(table, nullptr);
    ASSERT_NE(viewer, nullptr);
    EXPECT_FALSE(viewer->hasImage());
    table->selectRow(0);
    table->setCurrentIndex(table->model()->index(0, 0));
    ASSERT_TRUE(viewer->hasImage());
    EXPECT_EQ(viewer->imageSize(), QSize(1200, 600));
}

TEST(MainWindow, ReopensProjectWithPersistedImages)
{
    QTemporaryDir dir;
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), dir.filePath(QStringLiteral("src/a.png"))));
    QString root;
    {
        ui::MainWindow window;
        ASSERT_TRUE(window.createProject(dir.path(), QStringLiteral("P")));
        window.importPaths({dir.filePath(QStringLiteral("src"))}, false);
        root = window.project().rootPath();
    }
    ui::MainWindow window;
    ASSERT_TRUE(window.openProject(root));
    auto* table = window.findChild<QTableView*>(QStringLiteral("imageTable"));
    ASSERT_NE(table, nullptr);
    EXPECT_EQ(table->model()->rowCount(), 1);
}

TEST(ImageViewer, ZoomControlsAndFit)
{
    QTemporaryDir dir;
    const QString p = dir.filePath(QStringLiteral("a.png"));
    ASSERT_TRUE(support::savePng(support::syntheticImage(1200, 600), p));
    ui::ImageViewer viewer;
    viewer.resize(600, 400);
    QString err;
    ASSERT_TRUE(viewer.loadImage(p, &err)) << err.toStdString();
    viewer.actualSize();
    EXPECT_DOUBLE_EQ(viewer.zoomFactor(), 1.0);
    viewer.zoomIn();
    EXPECT_GT(viewer.zoomFactor(), 1.0);
    viewer.fitToWindow();
    EXPECT_LT(viewer.zoomFactor(), 1.0);
    viewer.clear();
    EXPECT_FALSE(viewer.hasImage());
}

TEST(ImageViewer, LoadFailureReportsError)
{
    ui::ImageViewer viewer;
    QString err;
    EXPECT_FALSE(viewer.loadImage(QStringLiteral("/nonexistent.png"), &err));
    EXPECT_FALSE(err.isEmpty());
}
