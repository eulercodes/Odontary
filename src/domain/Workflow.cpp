#include "domain/Workflow.h"

#include <QObject>

namespace odontary::domain
{

QString toString(WorkflowStatus status)
{
    switch (status) {
    case WorkflowStatus::Unassigned:
        return QStringLiteral("unassigned");
    case WorkflowStatus::Assigned:
        return QStringLiteral("assigned");
    case WorkflowStatus::Submitted:
        return QStringLiteral("submitted");
    case WorkflowStatus::InReview:
        return QStringLiteral("in_review");
    case WorkflowStatus::Returned:
        return QStringLiteral("returned");
    case WorkflowStatus::Approved:
        return QStringLiteral("approved");
    }
    return {};
}

QString displayName(WorkflowStatus status)
{
    switch (status) {
    case WorkflowStatus::Unassigned:
        return QObject::tr("Unassigned");
    case WorkflowStatus::Assigned:
        return QObject::tr("Assigned");
    case WorkflowStatus::Submitted:
        return QObject::tr("Submitted");
    case WorkflowStatus::InReview:
        return QObject::tr("In review");
    case WorkflowStatus::Returned:
        return QObject::tr("Returned");
    case WorkflowStatus::Approved:
        return QObject::tr("Approved");
    }
    return {};
}

std::optional<WorkflowStatus> workflowStatusFromString(const QString& text)
{
    for (auto s : {WorkflowStatus::Unassigned, WorkflowStatus::Assigned, WorkflowStatus::Submitted, WorkflowStatus::InReview,
                   WorkflowStatus::Returned, WorkflowStatus::Approved})
        if (toString(s) == text)
            return s;
    return std::nullopt;
}

QString toString(ReviewDecision decision)
{
    switch (decision) {
    case ReviewDecision::Accepted:
        return QStringLiteral("accepted");
    case ReviewDecision::Rejected:
        return QStringLiteral("rejected");
    case ReviewDecision::Edited:
        return QStringLiteral("edited");
    case ReviewDecision::AdjudicatedAccepted:
        return QStringLiteral("adjudicated_accepted");
    case ReviewDecision::AdjudicatedRejected:
        return QStringLiteral("adjudicated_rejected");
    }
    return {};
}

QString displayName(ReviewDecision decision)
{
    switch (decision) {
    case ReviewDecision::Accepted:
        return QObject::tr("Accepted");
    case ReviewDecision::Rejected:
        return QObject::tr("Rejected");
    case ReviewDecision::Edited:
        return QObject::tr("Edited by reviewer");
    case ReviewDecision::AdjudicatedAccepted:
        return QObject::tr("Adjudicated: annotation upheld");
    case ReviewDecision::AdjudicatedRejected:
        return QObject::tr("Adjudicated: annotation rejected");
    }
    return {};
}

std::optional<ReviewDecision> reviewDecisionFromString(const QString& text)
{
    for (auto d : {ReviewDecision::Accepted, ReviewDecision::Rejected, ReviewDecision::Edited,
                   ReviewDecision::AdjudicatedAccepted, ReviewDecision::AdjudicatedRejected})
        if (toString(d) == text)
            return d;
    return std::nullopt;
}

QString displayName(AnnotationReviewStatus status)
{
    switch (status) {
    case AnnotationReviewStatus::Pending:
        return QObject::tr("Pending");
    case AnnotationReviewStatus::Accepted:
        return QObject::tr("Accepted");
    case AnnotationReviewStatus::AcceptedWithEdits:
        return QObject::tr("Accepted (edited)");
    case AnnotationReviewStatus::Disputed:
        return QObject::tr("Disputed");
    case AnnotationReviewStatus::AdjudicatedAccepted:
        return QObject::tr("Adjudicated: kept");
    case AnnotationReviewStatus::AdjudicatedRejected:
        return QObject::tr("Adjudicated: excluded");
    }
    return {};
}

AnnotationReviewStatus deriveReviewStatus(const QVector<Review>& reviewsInOrder, int currentRevision)
{
    const Review* latest = nullptr;
    for (const Review& r : reviewsInOrder)
        if (r.annotationRevision == currentRevision)
            latest = &r;
    if (!latest)
        return AnnotationReviewStatus::Pending;
    switch (latest->decision) {
    case ReviewDecision::Accepted:
        return AnnotationReviewStatus::Accepted;
    case ReviewDecision::Edited:
        return AnnotationReviewStatus::AcceptedWithEdits;
    case ReviewDecision::Rejected:
        return AnnotationReviewStatus::Disputed;
    case ReviewDecision::AdjudicatedAccepted:
        return AnnotationReviewStatus::AdjudicatedAccepted;
    case ReviewDecision::AdjudicatedRejected:
        return AnnotationReviewStatus::AdjudicatedRejected;
    }
    return AnnotationReviewStatus::Pending;
}

bool isResolved(AnnotationReviewStatus status)
{
    return status != AnnotationReviewStatus::Pending && status != AnnotationReviewStatus::Disputed;
}

bool isIncludedInReference(AnnotationReviewStatus status)
{
    return status == AnnotationReviewStatus::Accepted || status == AnnotationReviewStatus::AcceptedWithEdits ||
           status == AnnotationReviewStatus::AdjudicatedAccepted;
}

} // namespace odontary::domain
