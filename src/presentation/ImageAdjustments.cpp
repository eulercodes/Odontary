#include "presentation/ImageAdjustments.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace odontary::ui
{

bool ImageAdjustments::isIdentity() const
{
    return brightness == 0 && contrast == 0 && std::abs(gamma - 1.0) < 1e-9 && !invert;
}

namespace
{

std::array<uchar, 256> buildLut(const ImageAdjustments& adj)
{
    std::array<uchar, 256> lut{};
    const double gamma = std::clamp(adj.gamma, 0.05, 10.0);
    const double factor = adj.contrast >= 0 ? 1.0 + adj.contrast / 25.0 : 1.0 + adj.contrast / 125.0;
    const double offset = adj.brightness / 100.0;
    for (int v = 0; v < 256; ++v) {
        double x = v / 255.0;
        x = std::pow(x, 1.0 / gamma);
        x = (x - 0.5) * factor + 0.5;
        x += offset;
        x = std::clamp(x, 0.0, 1.0);
        if (adj.invert)
            x = 1.0 - x;
        lut[static_cast<size_t>(v)] = static_cast<uchar>(std::lround(x * 255.0));
    }
    return lut;
}

} // namespace

QImage applyAdjustments(const QImage& source, const ImageAdjustments& adjustments)
{
    if (source.isNull() || adjustments.isIdentity())
        return source;
    const auto lut = buildLut(adjustments);
    if (source.format() == QImage::Format_Grayscale8 || source.format() == QImage::Format_Grayscale16 ||
        source.format() == QImage::Format_Indexed8 || source.format() == QImage::Format_Mono) {
        QImage out = source.convertToFormat(QImage::Format_Grayscale8);
        out.detach();
        for (int y = 0; y < out.height(); ++y) {
            uchar* line = out.scanLine(y);
            for (int x = 0; x < out.width(); ++x)
                line[x] = lut[line[x]];
        }
        return out;
    }
    QImage out = source.convertToFormat(QImage::Format_RGB32);
    out.detach();
    for (int y = 0; y < out.height(); ++y) {
        uchar* line = out.scanLine(y);
        for (int x = 0; x < out.width(); ++x) {
            uchar* px = line + static_cast<size_t>(x) * 4;
            px[0] = lut[px[0]];
            px[1] = lut[px[1]];
            px[2] = lut[px[2]];
        }
    }
    return out;
}

} // namespace odontary::ui
