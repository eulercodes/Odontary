#include "presentation/ImageAdjustments.h"

#include <gtest/gtest.h>

using namespace odontary::ui;

namespace
{

QImage gray(int a, int b)
{
    QImage img(2, 1, QImage::Format_Grayscale8);
    img.setPixel(0, 0, qRgb(a, a, a));
    img.setPixel(1, 0, qRgb(b, b, b));
    return img;
}

int px(const QImage& img, int x)
{
    return qGray(img.pixel(x, 0));
}

} // namespace

TEST(ImageAdjustments, IdentityReturnsSourceUnchanged)
{
    const QImage src = gray(40, 200);
    ImageAdjustments adj;
    EXPECT_TRUE(adj.isIdentity());
    const QImage out = applyAdjustments(src, adj);
    EXPECT_EQ(px(out, 0), 40);
    EXPECT_EQ(px(out, 1), 200);
}

TEST(ImageAdjustments, InvertAndDoubleInvert)
{
    ImageAdjustments adj;
    adj.invert = true;
    const QImage inverted = applyAdjustments(gray(0, 200), adj);
    EXPECT_EQ(px(inverted, 0), 255);
    EXPECT_EQ(px(inverted, 1), 55);
    EXPECT_EQ(px(applyAdjustments(inverted, adj), 1), 200);
}

TEST(ImageAdjustments, BrightnessShiftsAndClamps)
{
    ImageAdjustments adj;
    adj.brightness = 20;
    const QImage out = applyAdjustments(gray(100, 250), adj);
    EXPECT_NEAR(px(out, 0), 100 + 51, 2);
    EXPECT_EQ(px(out, 1), 255);
    adj.brightness = -100;
    EXPECT_EQ(px(applyAdjustments(gray(100, 250), adj), 0), 0);
}

TEST(ImageAdjustments, ContrastIncreasesSpreadAroundMidGray)
{
    ImageAdjustments adj;
    adj.contrast = 50;
    const QImage out = applyAdjustments(gray(100, 156), adj);
    EXPECT_LT(px(out, 0), 100);
    EXPECT_GT(px(out, 1), 156);
    adj.contrast = -100;
    const QImage flat = applyAdjustments(gray(0, 255), adj);
    EXPECT_LT(px(flat, 1) - px(flat, 0), 255);
}

TEST(ImageAdjustments, GammaAboveOneBrightensMidtones)
{
    ImageAdjustments adj;
    adj.gamma = 2.0;
    EXPECT_GT(px(applyAdjustments(gray(128, 128), adj), 0), 128);
    adj.gamma = 0.5;
    EXPECT_LT(px(applyAdjustments(gray(128, 128), adj), 0), 128);
    adj.gamma = 2.0;
    EXPECT_EQ(px(applyAdjustments(gray(0, 255), adj), 0), 0);
    EXPECT_EQ(px(applyAdjustments(gray(0, 255), adj), 1), 255);
}

TEST(ImageAdjustments, ColorImagesKeepSizeAndAreAdjusted)
{
    QImage color(4, 3, QImage::Format_RGB32);
    color.fill(QColor(10, 20, 30));
    ImageAdjustments adj;
    adj.invert = true;
    const QImage out = applyAdjustments(color, adj);
    EXPECT_EQ(out.size(), color.size());
    EXPECT_EQ(QColor(out.pixel(0, 0)), QColor(245, 235, 225));
}

TEST(ImageAdjustments, DoesNotModifySourceImage)
{
    const QImage src = gray(40, 200);
    ImageAdjustments adj;
    adj.invert = true;
    (void)applyAdjustments(src, adj);
    EXPECT_EQ(px(src, 0), 40);
}

TEST(ImageAdjustments, NullImageIsReturnedAsIs)
{
    ImageAdjustments adj;
    adj.invert = true;
    EXPECT_TRUE(applyAdjustments(QImage(), adj).isNull());
}
