#pragma once

#include "application/ProjectService.h"
#include "presentation/Theme.h"

#include <QMainWindow>

class QAction;
class QLabel;
class QPlainTextEdit;
class QStandardItemModel;
class QTableView;

namespace odontary::ui
{

class ImageViewer;

class MainWindow : public QMainWindow
{
    Q_OBJECT
  public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    bool openProject(const QString& directory);
    bool createProject(const QString& parentDirectory, const QString& name);
    void importPaths(const QStringList& paths, bool showSummary = true);
    app::ProjectService& project() { return m_project; }

  protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

  private:
    void buildActions();
    void buildMenus();
    void buildDocks();
    void refreshRepository();
    void updateState();
    void showSelectedImage();
    void setTheme(Theme theme);
    void onNewProject();
    void onOpenProject();
    void onImportFiles();
    void onImportFolder();
    void onBackup();
    void onRestore();

    app::ProjectService m_project;
    ImageViewer* m_viewer = nullptr;
    QTableView* m_table = nullptr;
    QStandardItemModel* m_model = nullptr;
    QPlainTextEdit* m_properties = nullptr;
    QLabel* m_statusProject = nullptr;
    QLabel* m_statusZoom = nullptr;

    QAction* m_newProject = nullptr;
    QAction* m_openProject = nullptr;
    QAction* m_closeProject = nullptr;
    QAction* m_importFiles = nullptr;
    QAction* m_importFolder = nullptr;
    QAction* m_backup = nullptr;
    QAction* m_restore = nullptr;
    QAction* m_quit = nullptr;
    QAction* m_fit = nullptr;
    QAction* m_actual = nullptr;
    QAction* m_zoomIn = nullptr;
    QAction* m_zoomOut = nullptr;
    QAction* m_darkTheme = nullptr;
    QAction* m_lightTheme = nullptr;
    QAction* m_about = nullptr;
};

} // namespace odontary::ui
