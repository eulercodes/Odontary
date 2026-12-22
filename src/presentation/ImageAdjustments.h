#pragma once

#include <QImage>

namespace odontary::ui
{

struct ImageAdjustments {
    int brightness = 0;
    int contrast = 0;
    double gamma = 1.0;
    bool invert = false;

    bool isIdentity() const;
    bool operator==(const ImageAdjustments&) const = default;
};

QImage applyAdjustments(const QImage& source, const ImageAdjustments& adjustments);

} // namespace odontary::ui
