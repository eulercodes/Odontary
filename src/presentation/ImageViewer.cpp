#include "presentation/ImageViewer.h"

#include "domain/Tooth.h"
#include "presentation/AnnotationBoxItem.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QImageReader>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace odontary::ui
{

namespace
{
constexpr double kMinZoom = 0.02;
constexpr double kMaxZoom = 32.0;
constexpr double kMinDrawSize = 4.0;
} // namespace

ImageViewer::ImageViewer(QWidget* parent) : QGraphicsView(parent), m_scene(new QGraphicsScene(this))
{
    setScene(m_scene);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setRenderHints(QPainter::SmoothPixmapTransform);
    setBackgroundBrush(palette().brush(QPalette::Base));
    setFrameShape(QFrame::NoFrame);
    connect(m_scene, &QGraphicsScene::selectionChanged, this, [this]() {
        if (m_blockSelection)
            return;
        qint64 id = 0;
        for (QGraphicsItem* item : m_scene->selectedItems()) {
            if (auto* box = dynamic_cast<AnnotationBoxItem*>(item)) {
                id = box->annotationId();
                break;
            }
        }
        m_selectedId = id;
        emit annotationSelected(id);
    });
}

ImageViewer::~ImageViewer()
{
    m_scene->blockSignals(true);
}

bool ImageViewer::loadImage(const QString& path, QString* error)
{
    QImageReader reader(path);
    reader.setAutoTransform(false);
    const QImage image = reader.read();
    if (image.isNull()) {
        if (error)
            *error = reader.errorString();
        return false;
    }
    clear();
    m_source = image;
    m_display = applyAdjustments(m_source, m_adjustments);
    m_item = m_scene->addPixmap(QPixmap::fromImage(m_display));
    m_item->setTransformationMode(Qt::SmoothTransformation);
    m_scene->setSceneRect(m_item->boundingRect());
    m_fitMode = true;
    fitToWindow();
    return true;
}

void ImageViewer::clearBoxes()
{
    m_blockSelection = true;
    for (AnnotationBoxItem* box : std::as_const(m_boxes)) {
        m_scene->removeItem(box);
        delete box;
    }
    m_boxes.clear();
    m_blockSelection = false;
}

void ImageViewer::clear()
{
    m_blockSelection = true;
    m_boxes.clear();
    m_rubber = nullptr;
    m_drawing = false;
    m_scene->clear();
    m_blockSelection = false;
    m_item = nullptr;
    m_source = QImage();
    m_display = QImage();
    m_selectedId = 0;
    m_scene->setSceneRect(QRectF());
    m_zoom = 1.0;
    applyViewTransform();
    viewport()->update();
    emit zoomChanged(m_zoom);
}

bool ImageViewer::hasImage() const
{
    return m_item != nullptr;
}

QSize ImageViewer::imageSize() const
{
    return m_item ? m_item->pixmap().size() : QSize();
}

void ImageViewer::applyViewTransform()
{
    resetTransform();
    rotate(m_rotation);
    scale(m_zoom, m_zoom);
}

void ImageViewer::setZoom(double factor)
{
    m_zoom = std::clamp(factor, kMinZoom, kMaxZoom);
    applyViewTransform();
    syncBoxScale();
    emit zoomChanged(m_zoom);
}

void ImageViewer::syncBoxScale()
{
    for (AnnotationBoxItem* box : std::as_const(m_boxes))
        box->setViewScale(m_zoom);
}

void ImageViewer::fitToWindow()
{
    if (!m_item)
        return;
    m_fitMode = true;
    QSizeF size = m_item->boundingRect().size();
    if (m_rotation % 180 != 0)
        size.transpose();
    const double zx = viewport()->width() / size.width();
    const double zy = viewport()->height() / size.height();
    setZoom(std::min(zx, zy));
    centerOn(m_item);
}

void ImageViewer::actualSize()
{
    if (!m_item)
        return;
    m_fitMode = false;
    setZoom(1.0);
}

void ImageViewer::zoomIn()
{
    if (!m_item)
        return;
    m_fitMode = false;
    setZoom(m_zoom * 1.25);
}

void ImageViewer::zoomOut()
{
    if (!m_item)
        return;
    m_fitMode = false;
    setZoom(m_zoom / 1.25);
}

void ImageViewer::wheelEvent(QWheelEvent* event)
{
    if (!m_item) {
        event->ignore();
        return;
    }
    const double steps = event->angleDelta().y() / 120.0;
    if (steps == 0.0) {
        event->ignore();
        return;
    }
    m_fitMode = false;
    setZoom(m_zoom * std::pow(1.15, steps));
    event->accept();
}

void ImageViewer::resizeEvent(QResizeEvent* event)
{
    QGraphicsView::resizeEvent(event);
    if (m_item && m_fitMode)
        fitToWindow();
}

void ImageViewer::paintEvent(QPaintEvent* event)
{
    QGraphicsView::paintEvent(event);
    if (m_item)
        return;
    QPainter painter(viewport());
    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(viewport()->rect(), Qt::AlignCenter, tr("No image loaded\nCreate or open a project, then import images"));
}

void ImageViewer::setRotation(int degrees)
{
    m_rotation = ((degrees % 360) + 360) % 360;
    m_rotation -= m_rotation % 90;
    if (m_item && m_fitMode)
        fitToWindow();
    else {
        applyViewTransform();
        syncBoxScale();
    }
}

void ImageViewer::rotateBy(int degrees)
{
    setRotation(m_rotation + degrees);
}

void ImageViewer::setAdjustments(const ImageAdjustments& adjustments)
{
    m_adjustments = adjustments;
    if (!m_item)
        return;
    m_display = applyAdjustments(m_source, m_adjustments);
    m_item->setPixmap(QPixmap::fromImage(m_display));
}

void ImageViewer::setTool(Tool tool)
{
    m_tool = tool;
    applyTool();
}

void ImageViewer::setEditingEnabled(bool enabled)
{
    m_editing = enabled;
    for (AnnotationBoxItem* box : std::as_const(m_boxes))
        box->setEditable(enabled);
}

void ImageViewer::applyTool()
{
    const bool draw = m_tool == Tool::Draw;
    setDragMode(draw ? QGraphicsView::NoDrag : QGraphicsView::ScrollHandDrag);
    viewport()->setCursor(draw ? Qt::CrossCursor : Qt::ArrowCursor);
    for (AnnotationBoxItem* box : std::as_const(m_boxes))
        box->setInteractive(!draw);
}

QPointF ImageViewer::clampToImage(const QPointF& p) const
{
    const QRectF r = m_item ? m_item->boundingRect() : QRectF();
    return QPointF(std::clamp(p.x(), r.left(), r.right()), std::clamp(p.y(), r.top(), r.bottom()));
}

void ImageViewer::mousePressEvent(QMouseEvent* event)
{
    if (m_tool == Tool::Draw && m_item && event->button() == Qt::LeftButton) {
        m_drawing = true;
        m_drawStart = clampToImage(mapToScene(event->position().toPoint()));
        QPen pen(QColor(22, 208, 220), 2.0, Qt::DashLine);
        pen.setCosmetic(true);
        m_rubber = m_scene->addRect(QRectF(m_drawStart, QSizeF(0, 0)), pen);
        m_rubber->setZValue(1000);
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);
}

void ImageViewer::mouseMoveEvent(QMouseEvent* event)
{
    if (m_drawing && m_rubber) {
        const QPointF p = clampToImage(mapToScene(event->position().toPoint()));
        m_rubber->setRect(QRectF(m_drawStart, p).normalized());
        event->accept();
        return;
    }
    QGraphicsView::mouseMoveEvent(event);
}

void ImageViewer::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_drawing && event->button() == Qt::LeftButton) {
        const QRectF rect = m_rubber ? m_rubber->rect() : QRectF();
        if (m_rubber) {
            m_scene->removeItem(m_rubber);
            delete m_rubber;
            m_rubber = nullptr;
        }
        m_drawing = false;
        event->accept();
        if (rect.width() >= kMinDrawSize && rect.height() >= kMinDrawSize)
            emit boxDrawn(rect);
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void ImageViewer::setAnnotations(const QVector<domain::Annotation>& annotations)
{
    const qint64 keepSelected = m_selectedId;
    clearBoxes();
    if (!m_item)
        return;
    const QSize size = imageSize();
    const QRectF bounds(0, 0, size.width(), size.height());
    const double imageArea = static_cast<double>(size.width()) * size.height();
    for (const domain::Annotation& a : annotations) {
        if (a.deleted || !a.geometry)
            continue;
        const auto* box = std::get_if<domain::BoundingBox>(&*a.geometry);
        if (!box)
            continue;
        const QRectF rect = box->toPixels(size);
        const QString label = a.toothFdi ? QString::number(*a.toothFdi) : QString();
        auto* item = new AnnotationBoxItem(a.id, rect, bounds, categoryColor(a.category),
                                           a.status == domain::FindingStatus::Uncertain, label);
        item->setZValue(10.0 + (1.0 - rect.width() * rect.height() / imageArea));
        item->setViewScale(m_zoom);
        item->setToolTip(QStringLiteral("%1 — %2").arg(domain::toString(a.category), domain::toString(a.status)));
        if (m_highlightTooth && a.toothFdi != m_highlightTooth)
            item->setOpacity(0.3);
        item->setEditable(m_editing);
        item->setInteractive(m_tool == Tool::Select);
        connect(item, &AnnotationBoxItem::geometryEdited, this, &ImageViewer::annotationGeometryEdited);
        m_scene->addItem(item);
        m_boxes.insert(a.id, item);
    }
    selectAnnotation(keepSelected);
}

void ImageViewer::selectAnnotation(qint64 id)
{
    m_blockSelection = true;
    m_scene->clearSelection();
    m_selectedId = 0;
    if (id != 0 && m_boxes.contains(id) && m_tool == Tool::Select) {
        m_boxes.value(id)->setSelected(true);
        m_selectedId = id;
    }
    m_blockSelection = false;
}

void ImageViewer::setHighlightedTooth(std::optional<int> tooth)
{
    m_highlightTooth = tooth;
}

QRectF ImageViewer::annotationRect(qint64 id) const
{
    const AnnotationBoxItem* box = m_boxes.value(id, nullptr);
    return box ? box->rect() : QRectF();
}

} // namespace odontary::ui
