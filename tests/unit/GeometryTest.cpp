#include "domain/Geometry.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

using namespace odontary::domain;

TEST(BoundingBox, ValidityRules)
{
    EXPECT_TRUE((BoundingBox{0.1, 0.2, 0.3, 0.4}).isValid());
    EXPECT_TRUE((BoundingBox{0.0, 0.0, 1.0, 1.0}).isValid());
    EXPECT_FALSE((BoundingBox{0.1, 0.1, 0.0, 0.2}).isValid());
    EXPECT_FALSE((BoundingBox{0.1, 0.1, 0.2, 0.0}).isValid());
    EXPECT_FALSE((BoundingBox{-0.1, 0.1, 0.2, 0.2}).isValid());
    EXPECT_FALSE((BoundingBox{0.9, 0.1, 0.2, 0.2}).isValid());
    EXPECT_FALSE((BoundingBox{0.1, 0.9, 0.2, 0.2}).isValid());
    EXPECT_FALSE((BoundingBox{std::nan(""), 0.1, 0.2, 0.2}).isValid());
    EXPECT_FALSE((BoundingBox{0.1, 0.1, std::numeric_limits<double>::infinity(), 0.2}).isValid());
}

TEST(BoundingBox, PixelRoundTrip)
{
    const QSize size(2400, 1200);
    const QRectF px(240, 120, 480, 360);
    const BoundingBox box = BoundingBox::fromPixels(px, size);
    EXPECT_NEAR(box.x, 0.1, 1e-12);
    EXPECT_NEAR(box.y, 0.1, 1e-12);
    EXPECT_NEAR(box.width, 0.2, 1e-12);
    EXPECT_NEAR(box.height, 0.3, 1e-12);
    const QRectF back = box.toPixels(size);
    EXPECT_NEAR(back.x(), px.x(), 1e-9);
    EXPECT_NEAR(back.height(), px.height(), 1e-9);
}

TEST(BoundingBox, NormalizedCoordinatesIndependentOfDisplayScale)
{
    const BoundingBox box{0.25, 0.25, 0.5, 0.5};
    EXPECT_EQ(box.toPixels(QSize(1000, 500)).width(), 500.0);
    EXPECT_EQ(box.toPixels(QSize(2000, 1000)).width(), 1000.0);
}

TEST(BoundingBox, FromPixelsClampsToImageAndNormalizesCorners)
{
    const QSize size(1000, 500);
    const BoundingBox box = BoundingBox::fromPixels(QRectF(QPointF(1200, 600), QPointF(900, 400)), size);
    EXPECT_TRUE(box.isValid());
    EXPECT_NEAR(box.x, 0.9, 1e-12);
    EXPECT_NEAR(box.y, 0.8, 1e-12);
    EXPECT_NEAR(box.x + box.width, 1.0, 1e-12);
    EXPECT_NEAR(box.y + box.height, 1.0, 1e-12);
}

TEST(BoundingBox, FromPixelsOutsideImageIsInvalid)
{
    EXPECT_FALSE(BoundingBox::fromPixels(QRectF(2000, 2000, 50, 50), QSize(1000, 500)).isValid());
    EXPECT_FALSE(BoundingBox::fromPixels(QRectF(10, 10, 50, 50), QSize()).isValid());
}

TEST(Geometry, JsonRoundTripAndKind)
{
    const Geometry g = BoundingBox{0.1, 0.2, 0.3, 0.4};
    EXPECT_EQ(geometryKind(g), QStringLiteral("bbox"));
    QString err;
    const auto back = geometryFromJson(geometryKind(g), geometryToJson(g), &err);
    ASSERT_TRUE(back.has_value()) << err.toStdString();
    EXPECT_EQ(std::get<BoundingBox>(*back), std::get<BoundingBox>(g));
}

TEST(Geometry, JsonRejectsUnknownKindAndMissingFields)
{
    QString err;
    EXPECT_FALSE(geometryFromJson(QStringLiteral("polygon"), QJsonObject(), &err).has_value());
    EXPECT_FALSE(err.isEmpty());
    EXPECT_FALSE(geometryFromJson(QStringLiteral("bbox"), QJsonObject{{QStringLiteral("x"), 0.1}}, &err).has_value());
}
