#include "presentation/MainWindow.h"

#include "domain/Tooth.h"
#include "presentation/AboutDialog.h"
#include "presentation/AdjustmentsPanel.h"
#include "presentation/AnnotationPanel.h"
#include "presentation/DentalChart.h"
#include "presentation/ImageViewer.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QDragEnterEvent>
#include <QFileInfo>
#include <QFontDatabase>
#include <QDropEvent>
#include <QFileDialog>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QSettings>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QUrl>

namespace odontary::ui
{

using namespace odontary::domain;

namespace
{

enum Column { ColId, ColName, ColFormat, ColSize, ColQuality, ColImported, ColCount };

QString qualityText(QualityStatus q)
{
    switch (q) {
    case QualityStatus::Ok:
        return QObject::tr("OK");
    case QualityStatus::LowResolution:
        return QObject::tr("Low resolution");
    case QualityStatus::LowContrast:
        return QObject::tr("Low contrast");
    case QualityStatus::TooDark:
        return QObject::tr("Too dark");
    case QualityStatus::TooBright:
        return QObject::tr("Too bright");
    case QualityStatus::Unknown:
        break;
    }
    return QObject::tr("Unknown");
}

QString humanSize(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes);
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Odontary"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon-256.png")));
    setAcceptDrops(true);
    resize(1400, 860);

    m_viewer = new ImageViewer(this);
    m_viewer->setObjectName(QStringLiteral("imageViewer"));
    setCentralWidget(m_viewer);

    buildActions();
    buildMenus();
    buildDocks();
    connectAnnotationUi();

    m_statusProject = new QLabel(tr("No project open"));
    m_statusZoom = new QLabel;
    statusBar()->addWidget(m_statusProject, 1);
    statusBar()->addPermanentWidget(m_statusZoom);
    connect(m_viewer, &ImageViewer::zoomChanged, this, [this](double z) {
        m_statusZoom->setText(m_viewer->hasImage() ? tr("Zoom %1%").arg(qRound(z * 100.0)) : QString());
    });

    QSettings settings;
    restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray());
    restoreState(settings.value(QStringLiteral("window/state")).toByteArray());
    updateState();
}

MainWindow::~MainWindow() = default;

void MainWindow::buildActions()
{
    auto make = [this](const QString& text, const QKeySequence& key = {}) {
        auto* a = new QAction(text, this);
        if (!key.isEmpty())
            a->setShortcut(key);
        return a;
    };
    m_newProject = make(tr("&New Project…"), QKeySequence::New);
    m_openProject = make(tr("&Open Project…"), QKeySequence::Open);
    m_closeProject = make(tr("&Close Project"), QKeySequence(Qt::CTRL | Qt::Key_W));
    m_importFiles = make(tr("Import &Images…"), QKeySequence(Qt::CTRL | Qt::Key_I));
    m_importFolder = make(tr("Import &Folder…"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_I));
    m_backup = make(tr("&Back Up Project Database"), QKeySequence(Qt::CTRL | Qt::Key_B));
    m_restore = make(tr("&Restore Database Backup…"));
    m_quit = make(tr("&Quit"), QKeySequence::Quit);
    m_fit = make(tr("&Fit to Window"), QKeySequence(Qt::CTRL | Qt::Key_0));
    m_actual = make(tr("&Original Size"), QKeySequence(Qt::CTRL | Qt::Key_1));
    m_zoomIn = make(tr("Zoom &In"), QKeySequence::ZoomIn);
    m_zoomOut = make(tr("Zoom &Out"), QKeySequence::ZoomOut);
    m_darkTheme = make(tr("&Dark"));
    m_lightTheme = make(tr("&Light"));
    m_darkTheme->setCheckable(true);
    m_lightTheme->setCheckable(true);
    m_about = make(tr("&About Odontary"));
    m_undo = make(tr("&Undo"), QKeySequence::Undo);
    m_redo = make(tr("&Redo"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z));
    m_redo->setShortcuts({QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z), QKeySequence(Qt::CTRL | Qt::Key_Y)});
    m_deleteAnnotation = make(tr("&Delete Annotation"), QKeySequence::Delete);
    m_selectTool = make(tr("&Select / Edit"), QKeySequence(Qt::Key_V));
    m_drawTool = make(tr("Draw &Box"), QKeySequence(Qt::Key_B));
    m_selectTool->setCheckable(true);
    m_drawTool->setCheckable(true);
    m_selectTool->setChecked(true);
    m_undo->setObjectName(QStringLiteral("actionUndo"));
    m_redo->setObjectName(QStringLiteral("actionRedo"));
    m_deleteAnnotation->setObjectName(QStringLiteral("actionDeleteAnnotation"));
    m_selectTool->setObjectName(QStringLiteral("actionSelectTool"));
    m_drawTool->setObjectName(QStringLiteral("actionDrawTool"));

    connect(m_newProject, &QAction::triggered, this, &MainWindow::onNewProject);
    connect(m_openProject, &QAction::triggered, this, &MainWindow::onOpenProject);
    connect(m_closeProject, &QAction::triggered, this, [this]() {
        m_viewer->clear();
        m_project.close();
        resetAnnotationServices();
        refreshRepository();
        refreshAnnotations();
        updateState();
    });
    connect(m_importFiles, &QAction::triggered, this, &MainWindow::onImportFiles);
    connect(m_importFolder, &QAction::triggered, this, &MainWindow::onImportFolder);
    connect(m_backup, &QAction::triggered, this, &MainWindow::onBackup);
    connect(m_restore, &QAction::triggered, this, &MainWindow::onRestore);
    connect(m_quit, &QAction::triggered, this, &QWidget::close);
    connect(m_fit, &QAction::triggered, m_viewer, &ImageViewer::fitToWindow);
    connect(m_actual, &QAction::triggered, m_viewer, &ImageViewer::actualSize);
    connect(m_zoomIn, &QAction::triggered, m_viewer, &ImageViewer::zoomIn);
    connect(m_zoomOut, &QAction::triggered, m_viewer, &ImageViewer::zoomOut);
    connect(m_darkTheme, &QAction::triggered, this, [this]() { setTheme(Theme::Dark); });
    connect(m_lightTheme, &QAction::triggered, this, [this]() { setTheme(Theme::Light); });
    connect(m_about, &QAction::triggered, this, [this]() { AboutDialog(this).exec(); });
    connect(m_undo, &QAction::triggered, this, [this]() { onUndo(); });
    connect(m_redo, &QAction::triggered, this, [this]() { onRedo(); });
    connect(m_deleteAnnotation, &QAction::triggered, this, [this]() {
        if (m_selectedAnnotationId != 0)
            onDeleteAnnotation(m_selectedAnnotationId);
    });
    auto* tools = new QActionGroup(this);
    tools->addAction(m_selectTool);
    tools->addAction(m_drawTool);
    connect(m_selectTool, &QAction::triggered, this, [this]() { m_viewer->setTool(ImageViewer::Tool::Select); });
    connect(m_drawTool, &QAction::triggered, this, [this]() { m_viewer->setTool(ImageViewer::Tool::Draw); });

    const bool dark = QSettings().value(QStringLiteral("ui/theme"), QStringLiteral("dark")).toString() != QLatin1String("light");
    m_darkTheme->setChecked(dark);
    m_lightTheme->setChecked(!dark);
}

void MainWindow::buildMenus()
{
    QMenu* file = menuBar()->addMenu(tr("&File"));
    file->addAction(m_newProject);
    file->addAction(m_openProject);
    file->addAction(m_closeProject);
    file->addSeparator();
    file->addAction(m_importFiles);
    file->addAction(m_importFolder);
    file->addSeparator();
    file->addAction(m_backup);
    file->addAction(m_restore);
    file->addSeparator();
    file->addAction(m_quit);

    QMenu* edit = menuBar()->addMenu(tr("&Edit"));
    edit->addAction(m_undo);
    edit->addAction(m_redo);
    edit->addSeparator();
    edit->addAction(m_selectTool);
    edit->addAction(m_drawTool);
    edit->addAction(m_deleteAnnotation);

    QMenu* view = menuBar()->addMenu(tr("&View"));
    view->addAction(m_fit);
    view->addAction(m_actual);
    view->addAction(m_zoomIn);
    view->addAction(m_zoomOut);
    view->addSeparator();
    QMenu* theme = view->addMenu(tr("&Theme"));
    auto* group = new QActionGroup(this);
    group->addAction(m_darkTheme);
    group->addAction(m_lightTheme);
    theme->addAction(m_darkTheme);
    theme->addAction(m_lightTheme);

    QMenu* help = menuBar()->addMenu(tr("&Help"));
    help->addAction(m_about);

    QToolBar* tb = addToolBar(tr("Main"));
    tb->setObjectName(QStringLiteral("mainToolbar"));
    tb->setMovable(false);
    tb->addAction(m_newProject);
    tb->addAction(m_openProject);
    tb->addSeparator();
    tb->addAction(m_importFiles);
    tb->addAction(m_importFolder);
    tb->addSeparator();
    tb->addAction(m_selectTool);
    tb->addAction(m_drawTool);
    tb->addAction(m_undo);
    tb->addAction(m_redo);
    tb->addSeparator();
    tb->addAction(m_fit);
    tb->addAction(m_actual);
    tb->addAction(m_zoomIn);
    tb->addAction(m_zoomOut);
}

void MainWindow::buildDocks()
{
    m_model = new QStandardItemModel(0, ColCount, this);
    m_model->setHorizontalHeaderLabels({tr("ID"), tr("Name"), tr("Format"), tr("Size"), tr("Quality"), tr("Imported (UTC)")});

    m_table = new QTableView;
    m_table->setObjectName(QStringLiteral("imageTable"));
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSortingEnabled(true);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this]() { showSelectedImage(); });

    auto* repoDock = new QDockWidget(tr("Image Repository"), this);
    repoDock->setObjectName(QStringLiteral("repositoryDock"));
    repoDock->setWidget(m_table);
    addDockWidget(Qt::LeftDockWidgetArea, repoDock);

    m_annotationPanel = new AnnotationPanel;
    auto* annDock = new QDockWidget(tr("Annotations"), this);
    annDock->setObjectName(QStringLiteral("annotationsDock"));
    annDock->setWidget(m_annotationPanel);
    addDockWidget(Qt::RightDockWidgetArea, annDock);

    m_properties = new QPlainTextEdit;
    m_properties->setObjectName(QStringLiteral("propertiesView"));
    m_properties->setReadOnly(true);
    m_properties->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    auto* propDock = new QDockWidget(tr("Image Properties"), this);
    propDock->setObjectName(QStringLiteral("propertiesDock"));
    propDock->setWidget(m_properties);
    addDockWidget(Qt::RightDockWidgetArea, propDock);

    m_adjustments = new AdjustmentsPanel;
    auto* adjDock = new QDockWidget(tr("Image Adjustments"), this);
    adjDock->setObjectName(QStringLiteral("adjustmentsDock"));
    adjDock->setWidget(m_adjustments);
    addDockWidget(Qt::RightDockWidgetArea, adjDock);
    tabifyDockWidget(propDock, adjDock);
    propDock->raise();

    m_chart = new DentalChart;
    auto* chartDock = new QDockWidget(tr("Dental Chart (FDI)"), this);
    chartDock->setObjectName(QStringLiteral("chartDock"));
    chartDock->setWidget(m_chart);
    addDockWidget(Qt::BottomDockWidgetArea, chartDock);

    QMenu* viewMenu = nullptr;
    for (QAction* a : menuBar()->actions())
        if (a->menu() && a->text() == tr("&View"))
            viewMenu = a->menu();
    if (viewMenu) {
        viewMenu->addSeparator();
        for (QDockWidget* d : {repoDock, annDock, propDock, adjDock, chartDock})
            viewMenu->addAction(d->toggleViewAction());
    }
    resizeDocks({repoDock, annDock}, {400, 400}, Qt::Horizontal);
    resizeDocks({chartDock}, {190}, Qt::Vertical);
}

void MainWindow::connectAnnotationUi()
{
    connect(m_viewer, &ImageViewer::boxDrawn, this, &MainWindow::onBoxDrawn);
    connect(m_viewer, &ImageViewer::annotationGeometryEdited, this, &MainWindow::onGeometryEdited);
    connect(m_viewer, &ImageViewer::annotationSelected, this, [this](qint64 id) {
        m_selectedAnnotationId = id;
        m_annotationPanel->selectAnnotation(id);
    });
    connect(m_annotationPanel, &AnnotationPanel::annotationSelected, this, [this](qint64 id) {
        m_selectedAnnotationId = id;
        m_viewer->selectAnnotation(id);
    });
    connect(m_annotationPanel, &AnnotationPanel::applyRequested, this, &MainWindow::onApplyEdit);
    connect(m_annotationPanel, &AnnotationPanel::deleteRequested, this, &MainWindow::onDeleteAnnotation);
    connect(m_annotationPanel, &AnnotationPanel::addWithoutRegionRequested, this, &MainWindow::onAddWithoutRegion);
    connect(m_chart, &DentalChart::toothSelected, this, [this](int) { refreshAnnotations(); });
    connect(m_chart, &DentalChart::toothStatusRequested, this, &MainWindow::onToothStatus);
    connect(m_adjustments, &AdjustmentsPanel::adjustmentsChanged, this,
            [this](const ImageAdjustments& a) { m_viewer->setAdjustments(a); });
    connect(m_adjustments, &AdjustmentsPanel::rotateRequested, this, [this](int deg) { m_viewer->rotateBy(deg); });
    connect(m_adjustments, &AdjustmentsPanel::resetRequested, this, [this]() { m_viewer->setRotation(0); });
}

void MainWindow::updateState()
{
    const bool open = m_project.isOpen();
    for (QAction* a : {m_closeProject, m_importFiles, m_importFolder, m_backup, m_restore})
        a->setEnabled(open);
    for (QAction* a : {m_fit, m_actual, m_zoomIn, m_zoomOut})
        a->setEnabled(open);
    if (open) {
        m_statusProject->setText(tr("Project: %1 — %2 image(s)").arg(m_project.name()).arg(m_project.imageCount()));
        setWindowTitle(tr("%1 — Odontary").arg(m_project.name()));
    } else {
        m_statusProject->setText(tr("No project open"));
        setWindowTitle(QStringLiteral("Odontary"));
        m_properties->clear();
    }
    updateUndoActions();
}

void MainWindow::updateUndoActions()
{
    m_undo->setEnabled(m_service && m_service->canUndo());
    m_redo->setEnabled(m_service && m_service->canRedo());
    m_deleteAnnotation->setEnabled(m_service && m_selectedAnnotationId != 0);
    const bool imageOpen = m_service && m_currentImageId != 0;
    m_drawTool->setEnabled(imageOpen);
    m_annotationPanel->setEnabledForImage(imageOpen);
}

void MainWindow::resetAnnotationServices()
{
    m_service.reset();
    m_repo.reset();
    m_currentImageId = 0;
    m_selectedAnnotationId = 0;
    if (m_project.isOpen()) {
        m_repo = std::make_unique<infra::AnnotationRepository>(m_project.database());
        m_service = std::make_unique<app::AnnotationService>(*m_repo, app::ProjectService::localActor());
    }
}

void MainWindow::refreshAnnotations()
{
    if (!m_repo || m_currentImageId == 0) {
        m_viewer->setAnnotations({});
        m_annotationPanel->setAnnotations({});
        m_chart->setToothStatuses({});
        m_chart->setFindingCounts({});
        updateUndoActions();
        return;
    }
    const auto all = m_repo->forImage(m_currentImageId);
    const std::optional<int> tooth = m_chart->selectedTooth();
    QVector<domain::Annotation> shown;
    QMap<int, int> counts;
    for (const domain::Annotation& a : all) {
        if (!tooth || a.toothFdi == tooth)
            shown.push_back(a);
        if (a.toothFdi)
            counts[*a.toothFdi] += 1;
    }
    m_viewer->setHighlightedTooth(tooth);
    m_viewer->setAnnotations(all);
    m_annotationPanel->setAnnotations(shown);
    m_chart->setToothStatuses(m_repo->toothStatuses(m_currentImageId));
    m_chart->setFindingCounts(counts);
    bool stillThere = false;
    for (const domain::Annotation& a : shown)
        stillThere = stillThere || a.id == m_selectedAnnotationId;
    if (!stillThere)
        m_selectedAnnotationId = 0;
    selectAnnotationEverywhere(m_selectedAnnotationId);
    updateUndoActions();
}

void MainWindow::selectAnnotationEverywhere(qint64 id)
{
    m_selectedAnnotationId = id;
    m_annotationPanel->selectAnnotation(id);
    m_viewer->selectAnnotation(id);
}

void MainWindow::reportError(const QString& title, const QString& text)
{
    statusBar()->showMessage(text, 10000);
    QMessageBox::warning(this, title, text);
}

void MainWindow::onBoxDrawn(const QRectF& pixelRect)
{
    if (!m_service || m_currentImageId == 0)
        return;
    domain::Annotation a;
    a.imageId = m_currentImageId;
    a.category = m_annotationPanel->drawCategory();
    a.toothFdi = m_chart->selectedTooth();
    a.status = domain::FindingStatus::Present;
    a.geometry = domain::BoundingBox::fromPixels(pixelRect, m_viewer->imageSize());
    QString err;
    const auto id = m_service->create(a, &err);
    if (!id) {
        reportError(tr("Cannot add annotation"), err);
        return;
    }
    m_selectedAnnotationId = *id;
    refreshAnnotations();
    statusBar()->showMessage(tr("Annotation %1 added").arg(*id), 5000);
}

void MainWindow::onGeometryEdited(qint64 id, const QRectF& pixelRect)
{
    if (!m_repo || !m_service)
        return;
    auto a = m_repo->get(id);
    if (!a)
        return;
    a->geometry = domain::BoundingBox::fromPixels(pixelRect, m_viewer->imageSize());
    QString err;
    if (!m_service->update(*a, &err))
        reportError(tr("Cannot update annotation"), err);
    m_selectedAnnotationId = id;
    refreshAnnotations();
}

void MainWindow::onApplyEdit(const domain::Annotation& edited)
{
    if (!m_repo || !m_service)
        return;
    const auto current = m_repo->get(edited.id);
    if (!current)
        return;
    domain::Annotation a = edited;
    a.revision = current->revision;
    QString err;
    if (!m_service->update(a, &err))
        reportError(tr("Cannot update annotation"), err);
    m_selectedAnnotationId = edited.id;
    refreshAnnotations();
}

void MainWindow::onDeleteAnnotation(qint64 id)
{
    if (!m_service)
        return;
    QString err;
    if (!m_service->remove(id, &err))
        reportError(tr("Cannot delete annotation"), err);
    m_selectedAnnotationId = 0;
    refreshAnnotations();
    statusBar()->showMessage(tr("Annotation deleted (Edit → Undo restores it)"), 5000);
}

void MainWindow::onAddWithoutRegion(domain::FindingStatus status)
{
    if (!m_service || m_currentImageId == 0)
        return;
    domain::Annotation a;
    a.imageId = m_currentImageId;
    a.category = m_annotationPanel->drawCategory();
    a.toothFdi = m_chart->selectedTooth();
    a.status = status;
    QString err;
    const auto id = m_service->create(a, &err);
    if (!id) {
        reportError(tr("Cannot add finding"), err);
        return;
    }
    m_selectedAnnotationId = *id;
    refreshAnnotations();
}

void MainWindow::onToothStatus(int fdi, domain::ToothStatus status)
{
    if (!m_repo || m_currentImageId == 0)
        return;
    QString err;
    if (!m_repo->setToothStatus(m_currentImageId, fdi, status, app::ProjectService::localActor(), &err))
        reportError(tr("Cannot set tooth status"), err);
    refreshAnnotations();
}

void MainWindow::onUndo()
{
    if (!m_service)
        return;
    QString err;
    if (!m_service->undo(&err) && !err.isEmpty())
        reportError(tr("Cannot undo"), err);
    refreshAnnotations();
}

void MainWindow::onRedo()
{
    if (!m_service)
        return;
    QString err;
    if (!m_service->redo(&err) && !err.isEmpty())
        reportError(tr("Cannot redo"), err);
    refreshAnnotations();
}

void MainWindow::refreshRepository()
{
    const qint64 keep = [this]() -> qint64 {
        const QModelIndex idx = m_table->currentIndex();
        return idx.isValid() ? m_model->item(idx.row(), ColId)->data(Qt::EditRole).toLongLong() : 0;
    }();
    m_table->setSortingEnabled(false);
    m_model->removeRows(0, m_model->rowCount());
    QString err;
    const auto images = m_project.listImages(&err);
    if (!err.isEmpty())
        statusBar()->showMessage(tr("Cannot list images: %1").arg(err), 8000);
    for (const ImageRecord& r : images) {
        auto* id = new QStandardItem;
        id->setData(r.id, Qt::EditRole);
        auto* name = new QStandardItem(r.originalName);
        auto* fmt = new QStandardItem(r.format);
        auto* size = new QStandardItem(QStringLiteral("%1 × %2").arg(r.width).arg(r.height));
        auto* quality = new QStandardItem(qualityText(r.quality));
        auto* when = new QStandardItem(r.importedAtUtc.left(16).replace(QLatin1Char('T'), QLatin1Char(' ')));
        m_model->appendRow({id, name, fmt, size, quality, when});
    }
    m_table->setSortingEnabled(true);
    m_table->resizeColumnsToContents();
    if (keep) {
        for (int row = 0; row < m_model->rowCount(); ++row) {
            if (m_model->item(row, ColId)->data(Qt::EditRole).toLongLong() == keep) {
                m_table->selectRow(row);
                break;
            }
        }
    }
}

void MainWindow::showSelectedImage()
{
    const QModelIndex idx = m_table->currentIndex();
    if (!idx.isValid() || !m_project.isOpen()) {
        return;
    }
    const qint64 id = m_model->item(idx.row(), ColId)->data(Qt::EditRole).toLongLong();
    const auto rec = m_project.image(id);
    if (!rec)
        return;
    QString err;
    if (!m_viewer->loadImage(m_project.absolutePath(rec->displayPath), &err)) {
        m_viewer->clear();
        m_currentImageId = 0;
        refreshAnnotations();
        QMessageBox::warning(this, tr("Cannot display image"), err);
    } else {
        m_currentImageId = id;
        m_selectedAnnotationId = 0;
        refreshAnnotations();
    }
    QStringList lines;
    lines << QStringLiteral("ID:           %1").arg(rec->id) << QStringLiteral("Name:         %1").arg(rec->originalName)
          << QStringLiteral("Format:       %1").arg(rec->format)
          << QStringLiteral("Dimensions:   %1 x %2 px").arg(rec->width).arg(rec->height)
          << QStringLiteral("File size:    %1").arg(humanSize(rec->sizeBytes))
          << QStringLiteral("Quality:      %1").arg(qualityText(rec->quality))
          << QStringLiteral("SHA-256:      %1").arg(rec->sha256) << QStringLiteral("Original:     %1").arg(rec->originalPath)
          << QStringLiteral("Displayed:    %1").arg(rec->displayPath)
          << QStringLiteral("Imported:     %1").arg(rec->importedAtUtc);
    if (rec->format == QLatin1String("DICOM"))
        lines << QStringLiteral("DICOM identifying tags present: %1").arg(rec->dicomIdentifiersPresent ? tr("yes") : tr("no"));
    lines << QStringLiteral("Burned-in text review: %1")
                 .arg(rec->burnedInTextReviewed ? tr("done") : tr("pending (inspect the image for identifying text)"));
    m_properties->setPlainText(lines.join(QLatin1Char('\n')));
}

void MainWindow::setTheme(Theme theme)
{
    QSettings().setValue(QStringLiteral("ui/theme"), theme == Theme::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
    applyTheme(*qApp, theme);
    m_viewer->setBackgroundBrush(palette().brush(QPalette::Base));
}

bool MainWindow::createProject(const QString& parentDirectory, const QString& name)
{
    QString err;
    m_viewer->clear();
    if (!m_project.create(parentDirectory, name, &err)) {
        QMessageBox::critical(this, tr("Cannot create project"), err);
        resetAnnotationServices();
        updateState();
        return false;
    }
    resetAnnotationServices();
    refreshRepository();
    refreshAnnotations();
    updateState();
    return true;
}

bool MainWindow::openProject(const QString& directory)
{
    QString err;
    m_viewer->clear();
    if (!m_project.open(directory, &err)) {
        QMessageBox::critical(this, tr("Cannot open project"), err);
        resetAnnotationServices();
        refreshRepository();
        refreshAnnotations();
        updateState();
        return false;
    }
    resetAnnotationServices();
    refreshRepository();
    refreshAnnotations();
    updateState();
    return true;
}

void MainWindow::onNewProject()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New Project"), tr("Project name:"), QLineEdit::Normal, QString(), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    const QString parent = QFileDialog::getExistingDirectory(this, tr("Choose where to create the project folder"));
    if (parent.isEmpty())
        return;
    createProject(parent, name);
}

void MainWindow::onOpenProject()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Open Odontary Project Folder"));
    if (!dir.isEmpty())
        openProject(dir);
}

void MainWindow::onImportFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        this, tr("Import Images"), QString(), tr("Dental images (*.dcm *.png *.jpg *.jpeg *.tif *.tiff);;All files (*)"));
    if (!files.isEmpty())
        importPaths(files);
}

void MainWindow::onImportFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Import Folder (including subfolders)"));
    if (!dir.isEmpty())
        importPaths({dir});
}

void MainWindow::importPaths(const QStringList& paths, bool showSummary)
{
    if (!m_project.isOpen()) {
        QMessageBox::information(this, tr("No project"), tr("Create or open a project before importing images."));
        return;
    }
    const int total = static_cast<int>(app::ProjectService::expandPaths(paths).size());
    QProgressDialog progress(tr("Importing images…"), tr("Cancel"), 0, total, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(300);
    const auto results = m_project.importPaths(paths, [&progress](int done, int) {
        progress.setValue(done);
        QCoreApplication::processEvents();
        return !progress.wasCanceled();
    });
    progress.close();

    int imported = 0, duplicates = 0, failed = 0;
    QStringList problems;
    for (const ImportResult& r : results) {
        switch (r.status) {
        case ImportResult::Status::Imported:
            ++imported;
            break;
        case ImportResult::Status::Duplicate:
            ++duplicates;
            problems << tr("Duplicate: %1 — %2").arg(QFileInfo(r.source).fileName(), r.message);
            break;
        case ImportResult::Status::Failed:
            ++failed;
            problems << tr("Failed: %1 — %2").arg(QFileInfo(r.source).fileName(), r.message);
            break;
        }
    }
    refreshRepository();
    updateState();
    statusBar()->showMessage(
        tr("Import finished: %1 imported, %2 duplicate, %3 failed").arg(imported).arg(duplicates).arg(failed), 10000);
    if (showSummary && (duplicates > 0 || failed > 0)) {
        QMessageBox box(failed > 0 ? QMessageBox::Warning : QMessageBox::Information, tr("Import summary"),
                        tr("%1 imported, %2 duplicate(s) skipped, %3 failed.").arg(imported).arg(duplicates).arg(failed),
                        QMessageBox::Ok, this);
        box.setDetailedText(problems.join(QLatin1Char('\n')));
        box.exec();
    }
}

void MainWindow::onBackup()
{
    QString file, err;
    if (m_project.backup(&file, &err))
        statusBar()->showMessage(tr("Database backup written: %1").arg(QFileInfo(file).fileName()), 10000);
    else
        QMessageBox::critical(this, tr("Backup failed"), err);
}

void MainWindow::onRestore()
{
    const QString file =
        QFileDialog::getOpenFileName(this, tr("Restore Database Backup"), m_project.absolutePath(QStringLiteral("backups")),
                                     tr("Odontary database backup (*.db)"));
    if (file.isEmpty())
        return;
    if (QMessageBox::question(
            this, tr("Restore backup"),
            tr("Replace the current project database with this backup? The current database is kept in the backups folder.")) !=
        QMessageBox::Yes)
        return;
    QString err;
    m_viewer->clear();
    if (!m_project.restoreBackup(file, &err))
        QMessageBox::critical(this, tr("Restore failed"), err);
    resetAnnotationServices();
    refreshRepository();
    refreshAnnotations();
    updateState();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event)
{
    QStringList paths;
    for (const QUrl& u : event->mimeData()->urls())
        if (u.isLocalFile())
            paths << u.toLocalFile();
    if (!paths.isEmpty())
        importPaths(paths);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    QSettings s;
    s.setValue(QStringLiteral("window/geometry"), saveGeometry());
    s.setValue(QStringLiteral("window/state"), saveState());
    m_service.reset();
    m_repo.reset();
    m_project.close();
    event->accept();
}

} // namespace odontary::ui
