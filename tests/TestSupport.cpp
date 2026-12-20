#include "TestSupport.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <cmath>

namespace odontary::support
{

QImage syntheticImage(int width, int height, int phase)
{
    QImage img(width, height, QImage::Format_Grayscale8);
    for (int y = 0; y < height; ++y) {
        uchar* line = img.scanLine(y);
        for (int x = 0; x < width; ++x) {
            const double v = 128.0 + 80.0 * std::sin((x + phase * 13) / 37.0) * std::cos(y / 23.0);
            line[x] = static_cast<uchar>(std::clamp(v, 0.0, 255.0));
        }
    }
    return img;
}

QImage uniformImage(int width, int height, int value)
{
    QImage img(width, height, QImage::Format_Grayscale8);
    img.fill(value);
    return img;
}

QImage lowContrastImage(int width, int height)
{
    QImage img(width, height, QImage::Format_Grayscale8);
    for (int y = 0; y < height; ++y) {
        uchar* line = img.scanLine(y);
        for (int x = 0; x < width; ++x)
            line[x] = static_cast<uchar>(128 + (x % 2) * 4);
    }
    return img;
}

bool savePng(const QImage& image, const QString& path)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    return image.save(path, "PNG");
}

bool writeBytes(const QString& path, const QByteArray& bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
}

} // namespace odontary::support
