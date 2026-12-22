#include "presentation/AdjustmentsPanel.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

namespace odontary::ui
{

AdjustmentsPanel::AdjustmentsPanel(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("adjustmentsPanel"));
    auto makeSlider = [this](int min, int max, int value) {
        auto* s = new QSlider(Qt::Horizontal);
        s->setRange(min, max);
        s->setValue(value);
        connect(s, &QSlider::valueChanged, this, [this]() { emitChanged(); });
        return s;
    };
    m_brightness = makeSlider(-100, 100, 0);
    m_contrast = makeSlider(-100, 100, 0);
    m_gamma = makeSlider(20, 500, 100);
    m_brightnessLabel = new QLabel;
    m_contrastLabel = new QLabel;
    m_gammaLabel = new QLabel;
    m_invert = new QCheckBox(tr("Invert"));
    connect(m_invert, &QCheckBox::toggled, this, [this]() { emitChanged(); });

    auto* grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("Brightness")), 0, 0);
    grid->addWidget(m_brightness, 0, 1);
    grid->addWidget(m_brightnessLabel, 0, 2);
    grid->addWidget(new QLabel(tr("Contrast")), 1, 0);
    grid->addWidget(m_contrast, 1, 1);
    grid->addWidget(m_contrastLabel, 1, 2);
    grid->addWidget(new QLabel(tr("Gamma")), 2, 0);
    grid->addWidget(m_gamma, 2, 1);
    grid->addWidget(m_gammaLabel, 2, 2);
    grid->setColumnStretch(1, 1);

    auto* left = new QPushButton(tr("Rotate ⟲ 90°"));
    auto* right = new QPushButton(tr("Rotate ⟳ 90°"));
    auto* resetButton = new QPushButton(tr("Reset"));
    connect(left, &QPushButton::clicked, this, [this]() { emit rotateRequested(-90); });
    connect(right, &QPushButton::clicked, this, [this]() { emit rotateRequested(90); });
    connect(resetButton, &QPushButton::clicked, this, [this]() { reset(); });

    auto* buttons = new QGridLayout;
    buttons->addWidget(left, 0, 0);
    buttons->addWidget(right, 0, 1);
    buttons->addWidget(m_invert, 1, 0);
    buttons->addWidget(resetButton, 1, 1);

    auto* note = new QLabel(
        tr("Adjustments change only how the image is displayed. Original files and annotation coordinates are never modified."));
    note->setWordWrap(true);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(grid);
    layout->addLayout(buttons);
    layout->addWidget(note);
    layout->addStretch(1);
    emitChanged();
}

ImageAdjustments AdjustmentsPanel::adjustments() const
{
    ImageAdjustments a;
    a.brightness = m_brightness->value();
    a.contrast = m_contrast->value();
    a.gamma = m_gamma->value() / 100.0;
    a.invert = m_invert->isChecked();
    return a;
}

void AdjustmentsPanel::setAdjustments(const ImageAdjustments& a)
{
    for (QWidget* w : {static_cast<QWidget*>(m_brightness), static_cast<QWidget*>(m_contrast), static_cast<QWidget*>(m_gamma),
                       static_cast<QWidget*>(m_invert)})
        w->blockSignals(true);
    m_brightness->setValue(a.brightness);
    m_contrast->setValue(a.contrast);
    m_gamma->setValue(qRound(a.gamma * 100.0));
    m_invert->setChecked(a.invert);
    for (QWidget* w : {static_cast<QWidget*>(m_brightness), static_cast<QWidget*>(m_contrast), static_cast<QWidget*>(m_gamma),
                       static_cast<QWidget*>(m_invert)})
        w->blockSignals(false);
    m_brightnessLabel->setText(QString::number(a.brightness));
    m_contrastLabel->setText(QString::number(a.contrast));
    m_gammaLabel->setText(QString::number(a.gamma, 'f', 2));
}

void AdjustmentsPanel::emitChanged()
{
    const ImageAdjustments a = adjustments();
    m_brightnessLabel->setText(QString::number(a.brightness));
    m_contrastLabel->setText(QString::number(a.contrast));
    m_gammaLabel->setText(QString::number(a.gamma, 'f', 2));
    emit adjustmentsChanged(a);
}

void AdjustmentsPanel::reset()
{
    setAdjustments(ImageAdjustments{});
    emit adjustmentsChanged(ImageAdjustments{});
    emit resetRequested();
}

} // namespace odontary::ui
