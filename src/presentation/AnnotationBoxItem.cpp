#include "presentation/AnnotationBoxItem.h"

#include <QCursor>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPen>

#include <algorithm>

namespace odontary::ui
{

namespace
{
constexpr qreal kMinSize = 4.0;
constexpr qreal kHandleTolerance = 6.0;
} // namespace

QColor categoryColor(domain::DiseaseCategory category)
{
    switch (category) {
    case domain::DiseaseCategory::Caries:
        return QColor(255, 159, 67);
    case domain::DiseaseCategory::ImpactedTooth:
        return QColor(162, 155, 254);
    case domain::DiseaseCategory::PeriapicalLesion:
        return QColor(255, 107, 107);
    }
    return QColor(22, 208, 220);
}

AnnotationBoxItem::AnnotationBoxItem(qint64 id, const QRectF& rect, const QRectF& bounds, const QColor& color, bool dashed,
                                     const QString& label, QGraphicsItem* parent)
    : QGraphicsObject(parent), m_id(id), m_rect(rect), m_bounds(bounds), m_color(color), m_dashed(dashed), m_label(label)
{
    setFlag(ItemIsSelectable, true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
}

void AnnotationBoxItem::setRect(const QRectF& rect)
{
    prepareGeometryChange();
    m_rect = rect;
    update();
}

void AnnotationBoxItem::setViewScale(qreal scale)
{
    if (scale <= 0.0 || qFuzzyCompare(scale, m_scale))
        return;
    prepareGeometryChange();
    m_scale = scale;
    update();
}

void AnnotationBoxItem::setInteractive(bool interactive)
{
    setAcceptedMouseButtons(interactive ? Qt::LeftButton : Qt::NoButton);
    setAcceptHoverEvents(interactive);
    if (!interactive)
        setSelected(false);
}

QRectF AnnotationBoxItem::boundingRect() const
{
    const qreal m = margin() + 2.0;
    return m_rect.adjusted(-m, -m - 20.0 / m_scale, m, m);
}

QPainterPath AnnotationBoxItem::shape() const
{
    QPainterPath path;
    path.addRect(m_rect.adjusted(-margin(), -margin(), margin(), margin()));
    return path;
}

void AnnotationBoxItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    QPen pen(m_color, isSelected() ? 3.0 : 2.0);
    pen.setCosmetic(true);
    pen.setStyle(m_dashed ? Qt::DashLine : Qt::SolidLine);
    painter->setPen(pen);
    QColor fill = m_color;
    fill.setAlpha(isSelected() ? 55 : 28);
    painter->setBrush(fill);
    painter->drawRect(m_rect);

    if (!m_label.isEmpty()) {
        painter->save();
        painter->translate(m_rect.topLeft());
        painter->scale(1.0 / m_scale, 1.0 / m_scale);
        QFont font = painter->font();
        font.setPointSize(9);
        font.setBold(true);
        painter->setFont(font);
        const QRectF box(0, -18, painter->fontMetrics().horizontalAdvance(m_label) + 8, 16);
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_color);
        painter->drawRect(box);
        painter->setPen(QColor(8, 20, 33));
        painter->drawText(box, Qt::AlignCenter, m_label);
        painter->restore();
    }

    if (isSelected()) {
        const qreal h = 6.0 / m_scale;
        QPen hp(m_color, 1.0);
        hp.setCosmetic(true);
        painter->setPen(hp);
        painter->setBrush(Qt::white);
        const QPointF cx = m_rect.center();
        for (const QPointF& p :
             {m_rect.topLeft(), m_rect.topRight(), m_rect.bottomLeft(), m_rect.bottomRight(), QPointF(cx.x(), m_rect.top()),
              QPointF(cx.x(), m_rect.bottom()), QPointF(m_rect.left(), cx.y()), QPointF(m_rect.right(), cx.y())})
            painter->drawRect(QRectF(p.x() - h / 2, p.y() - h / 2, h, h));
    }
}

int AnnotationBoxItem::hitTest(const QPointF& pos) const
{
    const qreal t = kHandleTolerance / m_scale;
    int edges = None;
    const bool withinX = pos.x() >= m_rect.left() - t && pos.x() <= m_rect.right() + t;
    const bool withinY = pos.y() >= m_rect.top() - t && pos.y() <= m_rect.bottom() + t;
    if (!withinX || !withinY)
        return None;
    if (std::abs(pos.x() - m_rect.left()) <= t)
        edges |= Left;
    else if (std::abs(pos.x() - m_rect.right()) <= t)
        edges |= Right;
    if (std::abs(pos.y() - m_rect.top()) <= t)
        edges |= Top;
    else if (std::abs(pos.y() - m_rect.bottom()) <= t)
        edges |= Bottom;
    if (edges != None)
        return edges;
    return m_rect.contains(pos) ? Move : None;
}

void AnnotationBoxItem::hoverMoveEvent(QGraphicsSceneHoverEvent* event)
{
    if (!m_editable) {
        setCursor(Qt::ArrowCursor);
        return;
    }
    const int hit = hitTest(event->pos());
    Qt::CursorShape shape = Qt::ArrowCursor;
    if (hit == Move)
        shape = Qt::SizeAllCursor;
    else if (hit == (Left | Top) || hit == (Right | Bottom))
        shape = Qt::SizeFDiagCursor;
    else if (hit == (Right | Top) || hit == (Left | Bottom))
        shape = Qt::SizeBDiagCursor;
    else if (hit & (Left | Right))
        shape = Qt::SizeHorCursor;
    else if (hit & (Top | Bottom))
        shape = Qt::SizeVerCursor;
    setCursor(shape);
}

void AnnotationBoxItem::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    const int hit = event->button() == Qt::LeftButton ? hitTest(event->pos()) : None;
    if (hit == None) {
        event->ignore();
        return;
    }
    if (scene())
        scene()->clearSelection();
    setSelected(true);
    if (!m_editable) {
        event->accept();
        return;
    }
    m_operation = hit;
    m_startRect = m_rect;
    m_startPos = event->scenePos();
    event->accept();
}

void AnnotationBoxItem::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
    if (m_operation == None)
        return;
    const QPointF delta = event->scenePos() - m_startPos;
    QRectF r = m_startRect;
    if (m_operation == Move) {
        r.translate(delta);
        if (r.left() < m_bounds.left())
            r.translate(m_bounds.left() - r.left(), 0);
        if (r.right() > m_bounds.right())
            r.translate(m_bounds.right() - r.right(), 0);
        if (r.top() < m_bounds.top())
            r.translate(0, m_bounds.top() - r.top());
        if (r.bottom() > m_bounds.bottom())
            r.translate(0, m_bounds.bottom() - r.bottom());
    } else {
        if (m_operation & Left)
            r.setLeft(std::clamp(m_startRect.left() + delta.x(), m_bounds.left(), m_startRect.right() - kMinSize));
        if (m_operation & Right)
            r.setRight(std::clamp(m_startRect.right() + delta.x(), m_startRect.left() + kMinSize, m_bounds.right()));
        if (m_operation & Top)
            r.setTop(std::clamp(m_startRect.top() + delta.y(), m_bounds.top(), m_startRect.bottom() - kMinSize));
        if (m_operation & Bottom)
            r.setBottom(std::clamp(m_startRect.bottom() + delta.y(), m_startRect.top() + kMinSize, m_bounds.bottom()));
    }
    setRect(r);
}

void AnnotationBoxItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    Q_UNUSED(event);
    const bool changed = m_operation != None && m_rect != m_startRect;
    m_operation = None;
    if (changed)
        emit geometryEdited(m_id, m_rect);
}

} // namespace odontary::ui
