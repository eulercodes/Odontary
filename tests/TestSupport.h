#pragma once

#include <QImage>
#include <QString>

namespace odontary::support
{

QImage syntheticImage(int width, int height, int phase = 0);
QImage uniformImage(int width, int height, int value);
QImage lowContrastImage(int width, int height);
bool savePng(const QImage& image, const QString& path);
bool writeBytes(const QString& path, const QByteArray& bytes);

} // namespace odontary::support
