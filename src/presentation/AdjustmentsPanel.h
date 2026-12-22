#pragma once

#include "presentation/ImageAdjustments.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QSlider;

namespace odontary::ui
{

class AdjustmentsPanel : public QWidget
{
    Q_OBJECT
  public:
    explicit AdjustmentsPanel(QWidget* parent = nullptr);

    ImageAdjustments adjustments() const;
    void setAdjustments(const ImageAdjustments& adjustments);

  signals:
    void adjustmentsChanged(const odontary::ui::ImageAdjustments& adjustments);
    void rotateRequested(int degrees);
    void resetRequested();

  private:
    void emitChanged();
    void reset();

    QSlider* m_brightness;
    QSlider* m_contrast;
    QSlider* m_gamma;
    QCheckBox* m_invert;
    QLabel* m_brightnessLabel;
    QLabel* m_contrastLabel;
    QLabel* m_gammaLabel;
};

} // namespace odontary::ui
