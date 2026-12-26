#include "domain/User.h"
#include "domain/Workflow.h"

#include <gtest/gtest.h>

using namespace odontary::domain;

namespace
{

Review review(int revision, ReviewDecision decision, qint64 id = 0)
{
    Review r;
    r.id = id;
    r.annotationRevision = revision;
    r.decision = decision;
    return r;
}

} // namespace

TEST(Roles, CapabilitiesMatchPolicy)
{
    EXPECT_TRUE(canAnnotate(Role::Annotator));
    EXPECT_FALSE(canAnnotate(Role::Reviewer));
    EXPECT_FALSE(canAnnotate(Role::Adjudicator));
    EXPECT_TRUE(canAnnotate(Role::Admin));
    EXPECT_FALSE(canReview(Role::Annotator));
    EXPECT_TRUE(canReview(Role::Reviewer));
    EXPECT_TRUE(canReview(Role::Adjudicator));
    EXPECT_TRUE(canReview(Role::Admin));
    EXPECT_FALSE(canAdjudicate(Role::Reviewer));
    EXPECT_TRUE(canAdjudicate(Role::Adjudicator));
    EXPECT_TRUE(canAdjudicate(Role::Admin));
    EXPECT_TRUE(canManage(Role::Admin));
    EXPECT_FALSE(canManage(Role::Adjudicator));
}

TEST(Roles, StringRoundTrip)
{
    for (Role r : {Role::Annotator, Role::Reviewer, Role::Adjudicator, Role::Admin})
        EXPECT_EQ(roleFromString(toString(r)).value(), r);
    EXPECT_FALSE(roleFromString(QStringLiteral("owner")).has_value());
}

TEST(Username, ValidationRules)
{
    for (const char* ok : {"ab", "local-user", "dr.smith", "a_b-c.1", "x1"})
        EXPECT_TRUE(isValidUsername(QString::fromLatin1(ok))) << ok;
    for (const char* bad : {"", "a", "A1", "-ab", ".ab", "has space", "tooooooooooooooooooooooooooooooooolong", "ünï"})
        EXPECT_FALSE(isValidUsername(QString::fromUtf8(bad))) << bad;
}

TEST(WorkflowStrings, RoundTrips)
{
    for (auto s : {WorkflowStatus::Unassigned, WorkflowStatus::Assigned, WorkflowStatus::Submitted, WorkflowStatus::InReview,
                   WorkflowStatus::Returned, WorkflowStatus::Approved})
        EXPECT_EQ(workflowStatusFromString(toString(s)).value(), s);
    for (auto d : {ReviewDecision::Accepted, ReviewDecision::Rejected, ReviewDecision::Edited,
                   ReviewDecision::AdjudicatedAccepted, ReviewDecision::AdjudicatedRejected})
        EXPECT_EQ(reviewDecisionFromString(toString(d)).value(), d);
    EXPECT_FALSE(workflowStatusFromString(QStringLiteral("x")).has_value());
}

TEST(ReviewStatus, NoReviewsIsPending)
{
    EXPECT_EQ(deriveReviewStatus({}, 1), AnnotationReviewStatus::Pending);
}

TEST(ReviewStatus, LatestDecisionOnCurrentRevisionWins)
{
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Accepted)}, 1), AnnotationReviewStatus::Accepted);
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Rejected)}, 1), AnnotationReviewStatus::Disputed);
    EXPECT_EQ(deriveReviewStatus({review(2, ReviewDecision::Edited)}, 2), AnnotationReviewStatus::AcceptedWithEdits);
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Rejected), review(1, ReviewDecision::AdjudicatedAccepted)}, 1),
              AnnotationReviewStatus::AdjudicatedAccepted);
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Rejected), review(1, ReviewDecision::AdjudicatedRejected)}, 1),
              AnnotationReviewStatus::AdjudicatedRejected);
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Rejected), review(1, ReviewDecision::Accepted)}, 1),
              AnnotationReviewStatus::Accepted);
}

TEST(ReviewStatus, DecisionsOnOlderRevisionsAreStale)
{
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Accepted)}, 2), AnnotationReviewStatus::Pending);
    EXPECT_EQ(deriveReviewStatus({review(1, ReviewDecision::Rejected), review(2, ReviewDecision::Accepted)}, 2),
              AnnotationReviewStatus::Accepted);
    EXPECT_EQ(deriveReviewStatus({review(2, ReviewDecision::Accepted), review(1, ReviewDecision::Rejected)}, 2),
              AnnotationReviewStatus::Accepted);
}

TEST(ReviewStatus, ResolutionAndInclusionRules)
{
    EXPECT_FALSE(isResolved(AnnotationReviewStatus::Pending));
    EXPECT_FALSE(isResolved(AnnotationReviewStatus::Disputed));
    for (auto s : {AnnotationReviewStatus::Accepted, AnnotationReviewStatus::AcceptedWithEdits,
                   AnnotationReviewStatus::AdjudicatedAccepted, AnnotationReviewStatus::AdjudicatedRejected})
        EXPECT_TRUE(isResolved(s));
    EXPECT_TRUE(isIncludedInReference(AnnotationReviewStatus::Accepted));
    EXPECT_TRUE(isIncludedInReference(AnnotationReviewStatus::AcceptedWithEdits));
    EXPECT_TRUE(isIncludedInReference(AnnotationReviewStatus::AdjudicatedAccepted));
    EXPECT_FALSE(isIncludedInReference(AnnotationReviewStatus::AdjudicatedRejected));
    EXPECT_FALSE(isIncludedInReference(AnnotationReviewStatus::Pending));
    EXPECT_FALSE(isIncludedInReference(AnnotationReviewStatus::Disputed));
}
