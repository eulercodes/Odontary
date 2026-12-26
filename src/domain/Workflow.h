#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

#include <optional>

namespace odontary::domain
{

enum class WorkflowStatus { Unassigned, Assigned, Submitted, InReview, Returned, Approved };

QString toString(WorkflowStatus status);
QString displayName(WorkflowStatus status);
std::optional<WorkflowStatus> workflowStatusFromString(const QString& text);

struct ImageWorkflow {
    qint64 imageId = 0;
    std::optional<qint64> annotatorId;
    std::optional<qint64> reviewerId;
    WorkflowStatus status = WorkflowStatus::Unassigned;
    QString updatedAt;
    QString updatedBy;
    std::optional<qint64> approvedBy;
    QString approvedAt;
};

enum class ReviewDecision { Accepted, Rejected, Edited, AdjudicatedAccepted, AdjudicatedRejected };

QString toString(ReviewDecision decision);
QString displayName(ReviewDecision decision);
std::optional<ReviewDecision> reviewDecisionFromString(const QString& text);

struct Review {
    qint64 id = 0;
    qint64 annotationId = 0;
    int annotationRevision = 0;
    ReviewDecision decision = ReviewDecision::Accepted;
    QString reviewer;
    QString comment;
    QString createdAt;
};

enum class AnnotationReviewStatus { Pending, Accepted, AcceptedWithEdits, Disputed, AdjudicatedAccepted, AdjudicatedRejected };

QString displayName(AnnotationReviewStatus status);

AnnotationReviewStatus deriveReviewStatus(const QVector<Review>& reviewsInOrder, int currentRevision);
bool isResolved(AnnotationReviewStatus status);
bool isIncludedInReference(AnnotationReviewStatus status);

} // namespace odontary::domain
