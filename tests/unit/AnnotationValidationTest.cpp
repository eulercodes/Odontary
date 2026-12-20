#include "domain/Annotation.h"

#include <gtest/gtest.h>

using namespace odontary::domain;

namespace
{

Annotation validPresent()
{
    Annotation a;
    a.imageId = 1;
    a.annotator = QStringLiteral("annotator-1");
    a.status = FindingStatus::Present;
    a.geometry = BoundingBox{0.1, 0.1, 0.1, 0.1};
    return a;
}

} // namespace

TEST(AnnotationValidation, ValidPresentAnnotationHasNoProblems)
{
    EXPECT_TRUE(validate(validPresent()).isEmpty());
}

TEST(AnnotationValidation, PresentRequiresValidGeometry)
{
    Annotation a = validPresent();
    a.geometry.reset();
    EXPECT_FALSE(validate(a).isEmpty());
    a.geometry = BoundingBox{0.5, 0.5, 0.0, 0.1};
    EXPECT_FALSE(validate(a).isEmpty());
}

TEST(AnnotationValidation, AbsentMustNotCarryGeometry)
{
    Annotation a = validPresent();
    a.status = FindingStatus::Absent;
    EXPECT_FALSE(validate(a).isEmpty());
    a.geometry.reset();
    EXPECT_TRUE(validate(a).isEmpty());
}

TEST(AnnotationValidation, UncertainAllowsOptionalGeometryButNotInvalidOne)
{
    Annotation a = validPresent();
    a.status = FindingStatus::Uncertain;
    EXPECT_TRUE(validate(a).isEmpty());
    a.geometry.reset();
    EXPECT_TRUE(validate(a).isEmpty());
    a.geometry = BoundingBox{0.9, 0.9, 0.5, 0.5};
    EXPECT_FALSE(validate(a).isEmpty());
}

TEST(AnnotationValidation, ToothAndQuadrantRules)
{
    Annotation a = validPresent();
    a.toothFdi = 55;
    EXPECT_FALSE(validate(a).isEmpty());
    a.toothFdi = 16;
    a.quadrant = 2;
    EXPECT_FALSE(validate(a).isEmpty());
    a.quadrant = 1;
    EXPECT_TRUE(validate(a).isEmpty());
    a.toothFdi.reset();
    a.quadrant = 7;
    EXPECT_FALSE(validate(a).isEmpty());
}

TEST(AnnotationValidation, RequiresAnnotatorAndImage)
{
    Annotation a = validPresent();
    a.annotator = QStringLiteral("  ");
    EXPECT_FALSE(validate(a).isEmpty());
    a = validPresent();
    a.imageId = 0;
    EXPECT_FALSE(validate(a).isEmpty());
}

TEST(AnnotationValidation, NormalizedDerivesQuadrantFromTooth)
{
    Annotation a = validPresent();
    a.toothFdi = 36;
    EXPECT_EQ(normalized(a).quadrant.value_or(0), 3);
}

TEST(AnnotationValidation, EnumStringRoundTrips)
{
    for (auto c : {DiseaseCategory::Caries, DiseaseCategory::ImpactedTooth, DiseaseCategory::PeriapicalLesion})
        EXPECT_EQ(categoryFromString(toString(c)).value(), c);
    for (auto s : {FindingStatus::Present, FindingStatus::Absent, FindingStatus::Uncertain})
        EXPECT_EQ(findingStatusFromString(toString(s)).value(), s);
    for (auto c : {Confidence::Unspecified, Confidence::Low, Confidence::Medium, Confidence::High})
        EXPECT_EQ(confidenceFromString(toString(c)).value(), c);
    EXPECT_FALSE(categoryFromString(QStringLiteral("x")).has_value());
}
