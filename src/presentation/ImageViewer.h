#pragma once

#include "domain/Annotation.h"
#include "presentation/ImageAdjustments.h"

#include <QGraphicsView>
#include <QImage>
#include <QMap>
#include <QVector>

#include <optional>

class QGraphicsPixmapItem;
class QGraphicsRectItem;

namespace odontary::ui
{

class AnnotationBoxItem;

class ImageViewer : public QGraphicsView
{
    Q_OBJECT
  public:
    enum class Tool { Select, Draw };

    explicit ImageViewer(QWidget* parent = nullptr);
    ~ImageViewer() override;

    bool loadImage(const QString& path, QString* error);
    void clear();
    bool hasImage() const;
    QSize imageSize() const;
    double zoomFactor() const { return m_zoom; }

    void setTool(Tool tool);
    void setEditingEnabled(bool enabled);
    Tool tool() const { return m_tool; }

    void setAnnotations(const QVector<domain::Annotation>& annotations);
    void selectAnnotation(qint64 id);
    void setHighlightedTooth(std::optional<int> tooth);
    int annotationItemCount() const { return static_cast<int>(m_boxes.size()); }
    QRectF annotationRect(qint64 id) const;

    void setAdjustments(const ImageAdjustments& adjustments);
    ImageAdjustments adjustments() const { return m_adjustments; }
    QImage displayedImage() const { return m_display; }
    void setRotation(int degrees);
    void rotateBy(int degrees);
    int rotation() const { return m_rotation; }

  public slots:
    void fitToWindow();
    void actualSize();
    void zoomIn();
    void zoomOut();

  signals:
    void zoomChanged(double factor);
    void boxDrawn(const QRectF& pixelRect);
    void annotationSelected(qint64 id);
    void annotationGeometryEdited(qint64 id, const QRectF& pixelRect);

  protected:
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

  private:
    void setZoom(double factor);
    void applyViewTransform();
    void rebuildPixmap();
    void clearBoxes();
    void syncBoxScale();
    void applyTool();
    QPointF clampToImage(const QPointF& scenePoint) const;

    QGraphicsScene* m_scene;
    QGraphicsPixmapItem* m_item = nullptr;
    QImage m_source;
    QImage m_display;
    ImageAdjustments m_adjustments;
    int m_rotation = 0;
    double m_zoom = 1.0;
    bool m_fitMode = true;

    Tool m_tool = Tool::Select;
    bool m_drawing = false;
    QPointF m_drawStart;
    QGraphicsRectItem* m_rubber = nullptr;

    QMap<qint64, AnnotationBoxItem*> m_boxes;
    qint64 m_selectedId = 0;
    bool m_blockSelection = false;
    bool m_editing = true;
    std::optional<int> m_highlightTooth;
};

} // namespace odontary::ui
