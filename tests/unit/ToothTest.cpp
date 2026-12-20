#include "domain/Tooth.h"

#include <QSet>
#include <gtest/gtest.h>

using namespace odontary::domain;

TEST(Fdi, ThirtyTwoDistinctValidPermanentTeeth)
{
    const auto teeth = fdi::permanentTeeth();
    EXPECT_EQ(teeth.size(), 32);
    QSet<int> unique(teeth.begin(), teeth.end());
    EXPECT_EQ(unique.size(), 32);
    for (int t : teeth)
        EXPECT_TRUE(fdi::isValid(t)) << t;
}

TEST(Fdi, RejectsInvalidNumbers)
{
    for (int n : {0, 9, 10, 19, 20, 29, 49, 50, 51, 99, -11, 108, 118})
        EXPECT_FALSE(fdi::isValid(n)) << n;
}

TEST(Fdi, QuadrantAndJaw)
{
    EXPECT_EQ(fdi::quadrant(16), 1);
    EXPECT_EQ(fdi::quadrant(28), 2);
    EXPECT_EQ(fdi::quadrant(36), 3);
    EXPECT_EQ(fdi::quadrant(41), 4);
    EXPECT_EQ(fdi::quadrant(55), 0);
    EXPECT_TRUE(fdi::isUpperJaw(11));
    EXPECT_TRUE(fdi::isUpperJaw(25));
    EXPECT_FALSE(fdi::isUpperJaw(31));
    EXPECT_FALSE(fdi::isUpperJaw(48));
    EXPECT_EQ(fdi::position(38), 8);
}

TEST(Fdi, DisplayName)
{
    EXPECT_EQ(fdi::displayName(18).toStdString(), "Upper right third molar (18)");
    EXPECT_EQ(fdi::displayName(33).toStdString(), "Lower left canine (33)");
}

TEST(ToothStatus, StringRoundTrip)
{
    for (auto s : {ToothStatus::Present, ToothStatus::Missing, ToothStatus::Uncertain, ToothStatus::NotAssessable}) {
        const auto parsed = toothStatusFromString(toString(s));
        ASSERT_TRUE(parsed.has_value());
        EXPECT_EQ(*parsed, s);
    }
    EXPECT_FALSE(toothStatusFromString(QStringLiteral("bogus")).has_value());
}
