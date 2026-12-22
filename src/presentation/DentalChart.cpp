#include "presentation/DentalChart.h"

#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

#include <algorithm>

namespace odontary::ui
{

using domain::ToothStatus;

namespace
{

constexpr qreal kMargin = 8.0;
constexpr qreal kCenterGap = 14.0;
constexpr qreal kRowGap = 14.0;
constexpr qreal kMaxToothHeight = 64.0;

QString statusText(ToothStatus status)
{
    switch (status) {
    case ToothStatus::Present:
        return QObject::tr("Present");
    case ToothStatus::Missing:
        return QObject::tr("Missing");
    case ToothStatus::Uncertain:
        return QObject::tr("Uncertain");
    case ToothStatus::NotAssessable:
        return QObject::tr("Not assessable");
    }
    return {};
}

} // namespace

DentalChart::DentalChart(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("dentalChart"));
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

QSize DentalChart::sizeHint() const
{
    return QSize(640, 170);
}

QSize DentalChart::minimumSizeHint() const
{
    return QSize(420, 120);
}

void DentalChart::setToothStatuses(const QMap<int, ToothStatus>& statuses)
{
    m_statuses = statuses;
    update();
}

void DentalChart::setFindingCounts(const QMap<int, int>& counts)
{
    m_counts = counts;
    update();
}

void DentalChart::setSelectedTooth(std::optional<int> tooth)
{
    m_selected = tooth;
    update();
}

QRectF DentalChart::toothRect(int fdi) const
{
    if (!domain::fdi::isValid(fdi))
        return {};
    const int q = domain::fdi::quadrant(fdi);
    const int p = domain::fdi::position(fdi);
    const bool rightSide = q == 1 || q == 4;
    const int col = rightSide ? 8 - p : 7 + p;
    const qreal toothW = (width() - 2 * kMargin - kCenterGap) / 16.0;
    const qreal toothH = std::min(kMaxToothHeight, (height() - 2 * kMargin - kRowGap) / 2.0);
    const qreal x = kMargin + col * toothW + (col >= 8 ? kCenterGap : 0.0);
    const qreal y = domain::fdi::isUpperJaw(fdi) ? kMargin : kMargin + toothH + kRowGap;
    return QRectF(x + 1.5, y, toothW - 3.0, toothH);
}

int DentalChart::toothAt(const QPointF& pos) const
{
    for (int fdi : domain::fdi::permanentTeeth())
        if (toothRect(fdi).contains(pos))
            return fdi;
    return 0;
}

void DentalChart::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QPalette& pal = palette();
    const QColor teal(22, 208, 220);
    const QColor amber(255, 184, 77);
    const QColor red(255, 107, 107);

    QFont font = p.font();
    font.setPointSize(9);
    p.setFont(font);

    for (int fdi : domain::fdi::permanentTeeth()) {
        const QRectF r = toothRect(fdi);
        const auto it = m_statuses.constFind(fdi);
        QColor outline = pal.color(QPalette::Mid);
        QBrush fill = pal.brush(QPalette::AlternateBase);
        Qt::PenStyle style = Qt::SolidLine;
        if (it != m_statuses.cend()) {
            switch (*it) {
            case ToothStatus::Present:
                outline = teal;
                fill = QBrush(QColor(22, 208, 220, 50));
                break;
            case ToothStatus::Missing:
                outline = red;
                fill = Qt::NoBrush;
                style = Qt::DashLine;
                break;
            case ToothStatus::Uncertain:
                outline = amber;
                fill = QBrush(QColor(255, 184, 77, 45));
                break;
            case ToothStatus::NotAssessable:
                outline = pal.color(QPalette::Mid);
                fill = QBrush(pal.color(QPalette::Mid), Qt::BDiagPattern);
                break;
            }
        }
        const bool selected = m_selected && *m_selected == fdi;
        p.setBrush(fill);
        p.setPen(QPen(selected ? pal.color(QPalette::Highlight).lighter(150) : outline, selected ? 3.0 : 1.5, style));
        p.drawRoundedRect(r, 6, 6);

        p.setPen(pal.color(QPalette::Text));
        p.drawText(r, Qt::AlignCenter, QString::number(fdi));

        const int count = m_counts.value(fdi, 0);
        if (count > 0) {
            const QRectF badge(r.right() - 14, r.top() - 5, 16, 16);
            p.setPen(Qt::NoPen);
            p.setBrush(teal);
            p.drawEllipse(badge);
            p.setPen(QColor(8, 20, 33));
            QFont small = font;
            small.setPointSize(8);
            small.setBold(true);
            p.setFont(small);
            p.drawText(badge, Qt::AlignCenter, QString::number(count));
            p.setFont(font);
        }
    }

    p.setPen(pal.color(QPalette::PlaceholderText));
    const QRectF upper = toothRect(11);
    const QRectF lower = toothRect(41);
    p.drawText(QRectF(0, upper.top(), kMargin + 2, upper.height()), Qt::AlignCenter, QStringLiteral("R"));
    p.drawText(QRectF(width() - kMargin - 2, lower.top(), kMargin + 2, lower.height()), Qt::AlignCenter, QStringLiteral("L"));
}

void DentalChart::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const int fdi = toothAt(event->position());
    if (fdi == 0 || (m_selected && *m_selected == fdi)) {
        m_selected.reset();
        update();
        emit toothSelected(0);
    } else {
        m_selected = fdi;
        update();
        emit toothSelected(fdi);
    }
}

void DentalChart::contextMenuEvent(QContextMenuEvent* event)
{
    const int fdi = toothAt(event->pos());
    if (fdi == 0)
        return;
    QMenu menu(this);
    menu.addSection(domain::fdi::displayName(fdi));
    const auto current = m_statuses.constFind(fdi);
    for (ToothStatus s : {ToothStatus::Present, ToothStatus::Missing, ToothStatus::Uncertain, ToothStatus::NotAssessable}) {
        QAction* a = menu.addAction(statusText(s));
        a->setCheckable(true);
        a->setChecked(current != m_statuses.cend() && *current == s);
        connect(a, &QAction::triggered, this, [this, fdi, s]() { emit toothStatusRequested(fdi, s); });
    }
    menu.exec(event->globalPos());
}

bool DentalChart::event(QEvent* e)
{
    if (e->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(e);
        const int fdi = toothAt(help->pos());
        if (fdi != 0) {
            const auto it = m_statuses.constFind(fdi);
            const QString status = it == m_statuses.cend() ? tr("not assessed yet") : statusText(*it);
            QToolTip::showText(
                help->globalPos(),
                tr("%1\nStatus: %2\nFindings: %3").arg(domain::fdi::displayName(fdi), status).arg(m_counts.value(fdi, 0)), this);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QWidget::event(e);
}

} // namespace odontary::ui
