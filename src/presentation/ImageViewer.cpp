#include "presentation/ImageViewer.h"

#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QImageReader>
#include <QPainter>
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
    m_item = m_scene->addPixmap(QPixmap::fromImage(image));
    m_item->setTransformationMode(Qt::SmoothTransformation);
    m_scene->setSceneRect(m_item->boundingRect());
    m_fitMode = true;
    fitToWindow();
    return true;
}

void ImageViewer::clear()
{
    m_scene->clear();
    m_item = nullptr;
    m_scene->setSceneRect(QRectF());
    resetTransform();
    m_zoom = 1.0;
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

void ImageViewer::setZoom(double factor)
{
    factor = std::clamp(factor, kMinZoom, kMaxZoom);
    resetTransform();
    scale(factor, factor);
    m_zoom = factor;
    emit zoomChanged(m_zoom);
}

void ImageViewer::fitToWindow()
{
    if (!m_item)
        return;
    m_fitMode = true;
    fitInView(m_item, Qt::KeepAspectRatio);
    m_zoom = transform().m11();
    emit zoomChanged(m_zoom);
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

} // namespace odontary::ui
