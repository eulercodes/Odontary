#pragma once

#include "domain/Tooth.h"

#include <QMap>
#include <QWidget>

#include <optional>

namespace odontary::ui
{

class DentalChart : public QWidget
{
    Q_OBJECT
  public:
    explicit DentalChart(QWidget* parent = nullptr);

    void setToothStatuses(const QMap<int, domain::ToothStatus>& statuses);
    void setFindingCounts(const QMap<int, int>& counts);
    void setSelectedTooth(std::optional<int> tooth);
    std::optional<int> selectedTooth() const { return m_selected; }
    QRectF toothRect(int fdi) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

  signals:
    void toothSelected(int fdi);
    void toothStatusRequested(int fdi, odontary::domain::ToothStatus status);

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    bool event(QEvent* event) override;

  private:
    int toothAt(const QPointF& pos) const;

    QMap<int, domain::ToothStatus> m_statuses;
    QMap<int, int> m_counts;
    std::optional<int> m_selected;
};

} // namespace odontary::ui
