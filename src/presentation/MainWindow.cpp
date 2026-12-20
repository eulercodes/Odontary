#include "presentation/MainWindow.h"

#include "presentation/AboutDialog.h"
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

    connect(m_newProject, &QAction::triggered, this, &MainWindow::onNewProject);
    connect(m_openProject, &QAction::triggered, this, &MainWindow::onOpenProject);
    connect(m_closeProject, &QAction::triggered, this, [this]() {
        m_viewer->clear();
        m_project.close();
        refreshRepository();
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

    m_properties = new QPlainTextEdit;
    m_properties->setObjectName(QStringLiteral("propertiesView"));
    m_properties->setReadOnly(true);
    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_properties->setFont(mono);
    auto* propDock = new QDockWidget(tr("Image Properties"), this);
    propDock->setObjectName(QStringLiteral("propertiesDock"));
    propDock->setWidget(m_properties);
    addDockWidget(Qt::RightDockWidgetArea, propDock);

    menuBar()->actions().at(1)->menu()->addSeparator();
    menuBar()->actions().at(1)->menu()->addAction(repoDock->toggleViewAction());
    menuBar()->actions().at(1)->menu()->addAction(propDock->toggleViewAction());
    resizeDocks({repoDock, propDock}, {420, 330}, Qt::Horizontal);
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
        QMessageBox::warning(this, tr("Cannot display image"), err);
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
        updateState();
        return false;
    }
    refreshRepository();
    updateState();
    return true;
}

bool MainWindow::openProject(const QString& directory)
{
    QString err;
    m_viewer->clear();
    if (!m_project.open(directory, &err)) {
        QMessageBox::critical(this, tr("Cannot open project"), err);
        refreshRepository();
        updateState();
        return false;
    }
    refreshRepository();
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
    refreshRepository();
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
    m_project.close();
    event->accept();
}

} // namespace odontary::ui
