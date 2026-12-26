#pragma once

#include "domain/Annotation.h"

#include <QColor>
#include <QGraphicsObject>

namespace odontary::ui
{

QColor categoryColor(domain::DiseaseCategory category);

class AnnotationBoxItem : public QGraphicsObject
{
    Q_OBJECT
  public:
    AnnotationBoxItem(qint64 id, const QRectF& rect, const QRectF& bounds, const QColor& color, bool dashed, const QString& label,
                      QGraphicsItem* parent = nullptr);

    qint64 annotationId() const { return m_id; }
    QRectF rect() const { return m_rect; }
    void setRect(const QRectF& rect);
    void setViewScale(qreal scale);
    void setInteractive(bool interactive);
    void setEditable(bool editable) { m_editable = editable; }

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

  signals:
    void geometryEdited(qint64 id, const QRectF& rect);

  protected:
    void hoverMoveEvent(QGraphicsSceneHoverEvent* event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;

  private:
    enum Edge { None = 0, Left = 1, Right = 2, Top = 4, Bottom = 8, Move = 16 };

    int hitTest(const QPointF& pos) const;
    qreal margin() const { return 8.0 / m_scale; }

    qint64 m_id;
    QRectF m_rect;
    QRectF m_bounds;
    QColor m_color;
    bool m_dashed;
    bool m_editable = true;
    QString m_label;
    qreal m_scale = 1.0;
    int m_operation = None;
    QRectF m_startRect;
    QPointF m_startPos;
};

} // namespace odontary::ui
