#pragma once

#include "application/AnnotationService.h"
#include "application/ProjectService.h"
#include "application/ReviewService.h"
#include "infrastructure/AnnotationRepository.h"
#include "infrastructure/ReviewRepository.h"
#include "presentation/Theme.h"

#include <QMainWindow>

#include <functional>
#include <memory>
#include <optional>

class QAction;
class QLabel;
class QPlainTextEdit;
class QStandardItemModel;
class QTableView;

namespace odontary::ui
{

class AdjustmentsPanel;
class AnnotationPanel;
class DentalChart;
class ImageViewer;
class ReviewPanel;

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
    bool signIn(const QString& username);
    std::optional<domain::User> currentUser() const { return m_user; }
    app::ReviewService* reviewService() { return m_review.get(); }
    void setModalDialogsEnabled(bool enabled) { m_modal = enabled; }
    QString lastError() const { return m_lastError; }

  protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

  private:
    void buildActions();
    void buildMenus();
    void buildDocks();
    void connectAnnotationUi();
    void refreshRepository();
    void refreshAnnotations();
    void resetAnnotationServices();
    void updateState();
    void updateUndoActions();
    void showSelectedImage();
    void setTheme(Theme theme);
    void selectAnnotationEverywhere(qint64 id);
    void onNewProject();
    void onOpenProject();
    void onImportFiles();
    void onImportFolder();
    void onBackup();
    void onRestore();
    void onBoxDrawn(const QRectF& pixelRect);
    void onGeometryEdited(qint64 id, const QRectF& pixelRect);
    void onApplyEdit(const domain::Annotation& edited);
    void onDeleteAnnotation(qint64 id);
    void onAddWithoutRegion(domain::FindingStatus status);
    void onToothStatus(int fdi, domain::ToothStatus status);
    void onUndo();
    void onRedo();
    void reportError(const QString& title, const QString& text);
    void applyUser();
    void computeActions();
    void updateReviewPanel();
    void updateWorkflowColumn();
    QString workflowText(qint64 imageId) const;
    bool runWorkflowAction(const QString& title, const std::function<bool(QString*)>& action);
    void onAssign();
    void onSignInDialog();
    void onUsersDialog();
    void onDisagreements();

    app::ProjectService m_project;
    std::unique_ptr<infra::AnnotationRepository> m_repo;
    std::unique_ptr<app::AnnotationService> m_service;
    std::unique_ptr<infra::ReviewRepository> m_reviewRepo;
    std::unique_ptr<app::ReviewService> m_review;
    std::optional<domain::User> m_user;
    app::ImageActions m_actions;
    bool m_modal = true;
    QString m_lastError;
    qint64 m_currentImageId = 0;
    qint64 m_selectedAnnotationId = 0;

    ImageViewer* m_viewer = nullptr;
    QTableView* m_table = nullptr;
    QStandardItemModel* m_model = nullptr;
    QPlainTextEdit* m_properties = nullptr;
    AnnotationPanel* m_annotationPanel = nullptr;
    DentalChart* m_chart = nullptr;
    AdjustmentsPanel* m_adjustments = nullptr;
    ReviewPanel* m_reviewPanel = nullptr;
    QLabel* m_statusUser = nullptr;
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
    QAction* m_undo = nullptr;
    QAction* m_redo = nullptr;
    QAction* m_deleteAnnotation = nullptr;
    QAction* m_selectTool = nullptr;
    QAction* m_drawTool = nullptr;
    QAction* m_fit = nullptr;
    QAction* m_actual = nullptr;
    QAction* m_zoomIn = nullptr;
    QAction* m_zoomOut = nullptr;
    QAction* m_darkTheme = nullptr;
    QAction* m_lightTheme = nullptr;
    QAction* m_about = nullptr;
    QAction* m_signInAction = nullptr;
    QAction* m_usersAction = nullptr;
    QAction* m_disagreementsAction = nullptr;
};

} // namespace odontary::ui
