#include "TestSupport.h"
#include "infrastructure/ImageImporter.h"

#include <gtest/gtest.h>

using namespace odontary;
using domain::QualityStatus;
using infra::ImageImporter;

TEST(Quality, GoodImageIsOk)
{
    EXPECT_EQ(ImageImporter::assessQuality(support::syntheticImage(1500, 700)), QualityStatus::Ok);
}

TEST(Quality, DarkImage)
{
    EXPECT_EQ(ImageImporter::assessQuality(support::uniformImage(1500, 700, 5)), QualityStatus::TooDark);
}

TEST(Quality, BrightImage)
{
    EXPECT_EQ(ImageImporter::assessQuality(support::uniformImage(1500, 700, 250)), QualityStatus::TooBright);
}

TEST(Quality, LowContrastImage)
{
    EXPECT_EQ(ImageImporter::assessQuality(support::lowContrastImage(1500, 700)), QualityStatus::LowContrast);
}

TEST(Quality, LowResolutionImage)
{
    EXPECT_EQ(ImageImporter::assessQuality(support::syntheticImage(400, 200)), QualityStatus::LowResolution);
}

TEST(Quality, NullImageIsUnknown)
{
    EXPECT_EQ(ImageImporter::assessQuality(QImage()), QualityStatus::Unknown);
}

TEST(Quality, StringRoundTrip)
{
    for (auto s : {QualityStatus::Ok, QualityStatus::LowResolution, QualityStatus::LowContrast, QualityStatus::TooDark,
                   QualityStatus::TooBright, QualityStatus::Unknown})
        EXPECT_EQ(domain::qualityFromString(domain::toString(s)), s);
}
