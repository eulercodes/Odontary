#pragma once

#include <QJsonObject>
#include <QRectF>
#include <QSize>
#include <QString>

#include <optional>
#include <variant>

namespace odontary::domain
{

struct BoundingBox {
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;

    bool isValid() const;
    QRectF toPixels(const QSize& imageSize) const;
    static BoundingBox fromPixels(const QRectF& rect, const QSize& imageSize);

    bool operator==(const BoundingBox&) const = default;
};

using Geometry = std::variant<BoundingBox>;

QString geometryKind(const Geometry& geometry);
QJsonObject geometryToJson(const Geometry& geometry);
std::optional<Geometry> geometryFromJson(const QString& kind, const QJsonObject& json, QString* error);
bool isValid(const Geometry& geometry, QString* error = nullptr);

} // namespace odontary::domain
