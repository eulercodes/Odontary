#include "domain/Geometry.h"

#include <algorithm>
#include <cmath>

namespace odontary::domain
{

namespace
{
constexpr double kEpsilon = 1e-9;
}

bool BoundingBox::isValid() const
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(width) || !std::isfinite(height))
        return false;
    if (x < -kEpsilon || y < -kEpsilon)
        return false;
    if (width <= kEpsilon || height <= kEpsilon)
        return false;
    return x + width <= 1.0 + kEpsilon && y + height <= 1.0 + kEpsilon;
}

QRectF BoundingBox::toPixels(const QSize& imageSize) const
{
    return QRectF(x * imageSize.width(), y * imageSize.height(), width * imageSize.width(), height * imageSize.height());
}

BoundingBox BoundingBox::fromPixels(const QRectF& rect, const QSize& imageSize)
{
    if (imageSize.isEmpty())
        return {};
    const QRectF bounds(0, 0, imageSize.width(), imageSize.height());
    const QRectF clipped = rect.normalized().intersected(bounds);
    BoundingBox box;
    box.x = clipped.x() / imageSize.width();
    box.y = clipped.y() / imageSize.height();
    box.width = clipped.width() / imageSize.width();
    box.height = clipped.height() / imageSize.height();
    return box;
}

QString geometryKind(const Geometry& geometry)
{
    return std::holds_alternative<BoundingBox>(geometry) ? QStringLiteral("bbox") : QString();
}

QJsonObject geometryToJson(const Geometry& geometry)
{
    const BoundingBox& b = std::get<BoundingBox>(geometry);
    return QJsonObject{
        {QStringLiteral("x"), b.x}, {QStringLiteral("y"), b.y}, {QStringLiteral("w"), b.width}, {QStringLiteral("h"), b.height}};
}

std::optional<Geometry> geometryFromJson(const QString& kind, const QJsonObject& json, QString* error)
{
    if (kind == QLatin1String("bbox")) {
        for (const char* key : {"x", "y", "w", "h"}) {
            if (!json.value(QLatin1String(key)).isDouble()) {
                if (error)
                    *error = QStringLiteral("Bounding box is missing numeric field '%1'").arg(QLatin1String(key));
                return std::nullopt;
            }
        }
        BoundingBox b;
        b.x = json.value(QStringLiteral("x")).toDouble();
        b.y = json.value(QStringLiteral("y")).toDouble();
        b.width = json.value(QStringLiteral("w")).toDouble();
        b.height = json.value(QStringLiteral("h")).toDouble();
        return Geometry{b};
    }
    if (error)
        *error = QStringLiteral("Unsupported geometry kind '%1'").arg(kind);
    return std::nullopt;
}

bool isValid(const Geometry& geometry, QString* error)
{
    if (const auto* box = std::get_if<BoundingBox>(&geometry)) {
        if (box->isValid())
            return true;
        if (error)
            *error = QStringLiteral("Bounding box must have positive size and lie within the image");
        return false;
    }
    return false;
}

} // namespace odontary::domain
