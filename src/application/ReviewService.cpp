#include "application/ReviewService.h"

#include <QDateTime>

namespace odontary::app
{

using namespace odontary::domain;

namespace
{

void setError(QString* target, const QString& text)
{
    if (target)
        *target = text;
}

bool inAnnotationPhase(WorkflowStatus s)
{
    return s == WorkflowStatus::Unassigned || s == WorkflowStatus::Assigned || s == WorkflowStatus::Returned;
}

bool inReviewPhase(WorkflowStatus s)
{
    return s == WorkflowStatus::Submitted || s == WorkflowStatus::InReview;
}

} // namespace

ReviewService::ReviewService(infra::ReviewRepository& reviews, infra::AnnotationRepository& annotations)
    : m_reviews(reviews), m_annotations(annotations)
{
}

std::optional<qint64> ReviewService::createUser(const User& actor, const QString& username, const QString& displayName, Role role,
                                                QString* error)
{
    if (!canManage(actor.role)) {
        setError(error, QStringLiteral("Only an administrator can create users"));
        return std::nullopt;
    }
    return m_reviews.createUser(username, displayName, role, actor.username, error);
}

bool ReviewService::changeRole(const User& actor, qint64 userId, Role role, QString* error)
{
    if (!canManage(actor.role)) {
        setError(error, QStringLiteral("Only an administrator can change roles"));
        return false;
    }
    const auto target = m_reviews.user(userId);
    if (!target) {
        setError(error, QStringLiteral("User does not exist"));
        return false;
    }
    if (target->role == Role::Admin && role != Role::Admin) {
        int admins = 0;
        for (const User& u : m_reviews.users())
            admins += u.role == Role::Admin ? 1 : 0;
        if (admins <= 1) {
            setError(error, QStringLiteral("The last administrator cannot be demoted"));
            return false;
        }
    }
    return m_reviews.setUserRole(userId, role, actor.username, error);
}

QVector<User> ReviewService::users() const
{
    return m_reviews.users();
}

std::optional<User> ReviewService::userByName(const QString& username) const
{
    return m_reviews.userByName(username);
}

std::optional<User> ReviewService::user(qint64 id) const
{
    return m_reviews.user(id);
}

ImageWorkflow ReviewService::workflow(qint64 imageId) const
{
    return m_reviews.workflow(imageId);
}

QMap<qint64, ImageWorkflow> ReviewService::workflows() const
{
    return m_reviews.workflows();
}

QSet<QString> ReviewService::annotatorsOf(qint64 imageId) const
{
    QSet<QString> names;
    const ImageWorkflow wf = m_reviews.workflow(imageId);
    if (wf.annotatorId)
        if (const auto u = m_reviews.user(*wf.annotatorId))
            names.insert(u->username);
    for (const Annotation& a : m_annotations.forImage(imageId))
        names.insert(a.annotator);
    return names;
}

AnnotationReviewStatus ReviewService::reviewStatus(const Annotation& annotation) const
{
    return deriveReviewStatus(m_reviews.reviews(annotation.id), annotation.revision);
}

QMap<qint64, AnnotationReviewStatus> ReviewService::reviewStatuses(qint64 imageId) const
{
    QMap<qint64, AnnotationReviewStatus> out;
    for (const Annotation& a : m_annotations.forImage(imageId))
        out.insert(a.id, reviewStatus(a));
    return out;
}

QVector<Review> ReviewService::history(qint64 annotationId) const
{
    return m_reviews.reviews(annotationId);
}

QStringList ReviewService::approvalBlockers(qint64 imageId) const
{
    QStringList blockers;
    const ImageWorkflow wf = m_reviews.workflow(imageId);
    if (!inReviewPhase(wf.status)) {
        blockers << QStringLiteral("The image has not been submitted for review");
        return blockers;
    }
    const auto annotations = m_annotations.forImage(imageId);
    if (annotations.isEmpty())
        blockers << QStringLiteral("The image has no annotations");
    for (const Annotation& a : annotations) {
        const AnnotationReviewStatus s = reviewStatus(a);
        if (s == AnnotationReviewStatus::Pending)
            blockers << QStringLiteral("Annotation %1 has not been reviewed").arg(a.id);
        else if (s == AnnotationReviewStatus::Disputed)
            blockers << QStringLiteral("Annotation %1 is disputed and needs adjudication or correction").arg(a.id);
    }
    return blockers;
}

ImageActions ReviewService::actionsFor(const User& actor, qint64 imageId) const
{
    ImageActions a;
    const ImageWorkflow wf = m_reviews.workflow(imageId);
    const QSet<QString> annotators = annotatorsOf(imageId);
    const auto assignedAnnotator = wf.annotatorId ? m_reviews.user(*wf.annotatorId) : std::nullopt;
    const auto assignedReviewer = wf.reviewerId ? m_reviews.user(*wf.reviewerId) : std::nullopt;

    if (inAnnotationPhase(wf.status)) {
        const bool roleOk = canAnnotate(actor.role);
        const bool assignmentOk = !assignedAnnotator || assignedAnnotator->id == actor.id || actor.role == Role::Admin;
        if (roleOk && assignmentOk) {
            a.editMode = EditMode::Annotate;
            a.canSubmit = !m_annotations.forImage(imageId).isEmpty();
        } else if (!roleOk) {
            a.editDeniedReason = QStringLiteral("Your role (%1) cannot annotate images").arg(toString(actor.role));
        } else {
            a.editDeniedReason = QStringLiteral("This image is assigned to %1").arg(assignedAnnotator->displayName);
        }
        a.canAssign = canManage(actor.role);
    } else if (inReviewPhase(wf.status)) {
        const bool independent = !annotators.contains(actor.username);
        const bool assignmentOk =
            !assignedReviewer || assignedReviewer->id == actor.id || actor.role == Role::Adjudicator || actor.role == Role::Admin;
        const bool eligible = canReview(actor.role) && independent && assignmentOk;
        if (eligible) {
            a.canReview = true;
            a.canReturn = true;
            a.editMode = EditMode::ReviewerEdit;
            a.approvalBlockers = approvalBlockers(imageId);
            a.canApprove = a.approvalBlockers.isEmpty();
        } else if (!independent) {
            a.editDeniedReason = QStringLiteral("This image is awaiting review; its annotators cannot change it or review it");
        } else if (!canReview(actor.role)) {
            a.editDeniedReason = QStringLiteral("This image is awaiting review; only a reviewer can change it");
        } else {
            a.editDeniedReason = QStringLiteral("This image is awaiting review by its assigned reviewer");
        }
        a.canAdjudicate = canAdjudicate(actor.role) && independent;
        a.canAssign = canManage(actor.role);
    } else {
        a.editDeniedReason = QStringLiteral("This image is approved and locked. Reopen it to make changes");
        a.canReopen = canAdjudicate(actor.role);
    }
    return a;
}

bool ReviewService::checkAnnotatorEdit(const User& actor, qint64 imageId, QString* reason) const
{
    const ImageActions a = actionsFor(actor, imageId);
    if (a.editMode == EditMode::Annotate)
        return true;
    setError(reason, a.editDeniedReason.isEmpty() ? QStringLiteral("Annotations on this image cannot be changed by you right now")
                                                  : a.editDeniedReason);
    return false;
}

bool ReviewService::touchWorkflow(ImageWorkflow wf, const User& actor, const QString& action, const QString& detail,
                                  QString* error)
{
    return m_reviews.saveWorkflow(wf, actor.username, action, detail, error);
}

void ReviewService::markInReview(const User& actor, qint64 imageId)
{
    ImageWorkflow wf = m_reviews.workflow(imageId);
    if (wf.status == WorkflowStatus::Submitted) {
        wf.status = WorkflowStatus::InReview;
        touchWorkflow(wf, actor, QStringLiteral("start_review"), QString(), nullptr);
    }
}

bool ReviewService::assign(const User& actor, qint64 imageId, std::optional<qint64> annotatorId, std::optional<qint64> reviewerId,
                           QString* error)
{
    if (!canManage(actor.role)) {
        setError(error, QStringLiteral("Only an administrator can assign images"));
        return false;
    }
    ImageWorkflow wf = m_reviews.workflow(imageId);
    if (wf.status == WorkflowStatus::Approved) {
        setError(error, QStringLiteral("The image is approved and locked; reopen it before reassigning"));
        return false;
    }
    std::optional<User> annotator = annotatorId ? m_reviews.user(*annotatorId) : std::nullopt;
    std::optional<User> reviewer = reviewerId ? m_reviews.user(*reviewerId) : std::nullopt;
    if (annotatorId && !annotator) {
        setError(error, QStringLiteral("Annotator does not exist"));
        return false;
    }
    if (reviewerId && !reviewer) {
        setError(error, QStringLiteral("Reviewer does not exist"));
        return false;
    }
    if (annotator && !canAnnotate(annotator->role)) {
        setError(error, QStringLiteral("%1 has the role %2 and cannot be an annotator")
                            .arg(annotator->displayName, toString(annotator->role)));
        return false;
    }
    if (reviewer && !canReview(reviewer->role)) {
        setError(
            error,
            QStringLiteral("%1 has the role %2 and cannot be a reviewer").arg(reviewer->displayName, toString(reviewer->role)));
        return false;
    }
    if (inReviewPhase(wf.status)) {
        if (annotatorId && annotatorId != wf.annotatorId) {
            setError(error,
                     QStringLiteral(
                         "The annotator cannot be changed after the image was submitted; return it to the annotator first"));
            return false;
        }
        annotatorId = wf.annotatorId;
        annotator = wf.annotatorId ? m_reviews.user(*wf.annotatorId) : std::nullopt;
    }
    if (annotator && reviewer && annotator->id == reviewer->id) {
        setError(error, QStringLiteral("The annotator and the reviewer must be different people"));
        return false;
    }
    if (reviewer && annotatorsOf(imageId).contains(reviewer->username)) {
        setError(error, QStringLiteral("%1 annotated this image and cannot review it").arg(reviewer->displayName));
        return false;
    }
    wf.annotatorId = annotatorId;
    wf.reviewerId = reviewerId;
    if (wf.status == WorkflowStatus::Unassigned || wf.status == WorkflowStatus::Assigned)
        wf.status = annotatorId ? WorkflowStatus::Assigned : WorkflowStatus::Unassigned;
    return touchWorkflow(
        wf, actor, QStringLiteral("assign"),
        QStringLiteral("annotator=%1 reviewer=%2")
            .arg(annotator ? annotator->username : QStringLiteral("-"), reviewer ? reviewer->username : QStringLiteral("-")),
        error);
}

bool ReviewService::submitForReview(const User& actor, qint64 imageId, QString* error)
{
    ImageWorkflow wf = m_reviews.workflow(imageId);
    if (!inAnnotationPhase(wf.status)) {
        setError(error, QStringLiteral("The image is already %1").arg(displayName(wf.status).toLower()));
        return false;
    }
    const ImageActions actions = actionsFor(actor, imageId);
    if (actions.editMode != EditMode::Annotate) {
        setError(error, actions.editDeniedReason);
        return false;
    }
    if (m_annotations.forImage(imageId).isEmpty()) {
        setError(error,
                 QStringLiteral(
                     "Add at least one annotation before submitting. Record absent findings explicitly if nothing was found"));
        return false;
    }
    if (!wf.annotatorId)
        wf.annotatorId = actor.id;
    if (wf.reviewerId && wf.reviewerId == wf.annotatorId) {
        setError(error, QStringLiteral("The assigned reviewer is also the annotator; change the assignment first"));
        return false;
    }
    wf.status = WorkflowStatus::Submitted;
    return touchWorkflow(wf, actor, QStringLiteral("submit"), QString(), error);
}

bool ReviewService::decide(const User& actor, qint64 annotationId, ReviewDecision decision, const QString& comment,
                           QString* error)
{
    if (decision != ReviewDecision::Accepted && decision != ReviewDecision::Rejected) {
        setError(error, QStringLiteral("Use adjudication for adjudicated decisions"));
        return false;
    }
    const auto a = m_annotations.get(annotationId);
    if (!a || a->deleted) {
        setError(error, QStringLiteral("Annotation does not exist"));
        return false;
    }
    const ImageActions actions = actionsFor(actor, a->imageId);
    if (!actions.canReview) {
        setError(error, actions.editDeniedReason.isEmpty() ? QStringLiteral("You cannot review this image right now")
                                                           : actions.editDeniedReason);
        return false;
    }
    if (decision == ReviewDecision::Rejected && comment.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A reason is required when rejecting an annotation"));
        return false;
    }
    Review r;
    r.annotationId = annotationId;
    r.annotationRevision = a->revision;
    r.decision = decision;
    r.reviewer = actor.username;
    r.comment = comment;
    if (!m_reviews.addReview(r, error))
        return false;
    markInReview(actor, a->imageId);
    return true;
}

bool ReviewService::editAsReviewer(const User& actor, const Annotation& edited, const QString& comment, QString* error)
{
    const auto current = m_annotations.get(edited.id);
    if (!current || current->deleted) {
        setError(error, QStringLiteral("Annotation does not exist"));
        return false;
    }
    const ImageActions actions = actionsFor(actor, current->imageId);
    if (actions.editMode != EditMode::ReviewerEdit) {
        setError(error, actions.editDeniedReason.isEmpty() ? QStringLiteral("You cannot edit this annotation as a reviewer")
                                                           : actions.editDeniedReason);
        return false;
    }
    if (!m_annotations.update(edited, current->revision, actor.username, error))
        return false;
    const auto after = m_annotations.get(edited.id);
    Review r;
    r.annotationId = edited.id;
    r.annotationRevision = after ? after->revision : current->revision + 1;
    r.decision = ReviewDecision::Edited;
    r.reviewer = actor.username;
    r.comment = comment;
    if (!m_reviews.addReview(r, error))
        return false;
    markInReview(actor, current->imageId);
    return true;
}

bool ReviewService::adjudicate(const User& actor, qint64 annotationId, bool upholdAnnotation, const QString& comment,
                               QString* error)
{
    const auto a = m_annotations.get(annotationId);
    if (!a || a->deleted) {
        setError(error, QStringLiteral("Annotation does not exist"));
        return false;
    }
    const ImageActions actions = actionsFor(actor, a->imageId);
    if (!actions.canAdjudicate) {
        setError(error, QStringLiteral(
                            "You cannot adjudicate on this image (adjudicator or administrator role, and not its annotator)"));
        return false;
    }
    const QVector<Review> history = m_reviews.reviews(annotationId);
    if (deriveReviewStatus(history, a->revision) != AnnotationReviewStatus::Disputed) {
        setError(error, QStringLiteral("Only a disputed annotation can be adjudicated"));
        return false;
    }
    if (comment.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A reason is required for an adjudication"));
        return false;
    }
    for (const Review& r : history) {
        if (r.annotationRevision == a->revision && r.decision == ReviewDecision::Rejected && r.reviewer == actor.username) {
            setError(error, QStringLiteral("You rejected this annotation and cannot adjudicate it"));
            return false;
        }
    }
    Review r;
    r.annotationId = annotationId;
    r.annotationRevision = a->revision;
    r.decision = upholdAnnotation ? ReviewDecision::AdjudicatedAccepted : ReviewDecision::AdjudicatedRejected;
    r.reviewer = actor.username;
    r.comment = comment;
    if (!m_reviews.addReview(r, error))
        return false;
    markInReview(actor, a->imageId);
    return true;
}

bool ReviewService::returnToAnnotator(const User& actor, qint64 imageId, const QString& comment, QString* error)
{
    const ImageActions actions = actionsFor(actor, imageId);
    if (!actions.canReturn) {
        setError(error,
                 actions.editDeniedReason.isEmpty() ? QStringLiteral("You cannot return this image") : actions.editDeniedReason);
        return false;
    }
    if (comment.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A comment explaining what needs to change is required"));
        return false;
    }
    ImageWorkflow wf = m_reviews.workflow(imageId);
    wf.status = WorkflowStatus::Returned;
    return touchWorkflow(wf, actor, QStringLiteral("return"), comment.trimmed(), error);
}

bool ReviewService::approve(const User& actor, qint64 imageId, QString* error)
{
    const ImageActions actions = actionsFor(actor, imageId);
    if (!actions.canReview) {
        setError(error,
                 actions.editDeniedReason.isEmpty() ? QStringLiteral("You cannot approve this image") : actions.editDeniedReason);
        return false;
    }
    if (!actions.approvalBlockers.isEmpty()) {
        setError(error, actions.approvalBlockers.join(QStringLiteral("; ")));
        return false;
    }
    ImageWorkflow wf = m_reviews.workflow(imageId);
    wf.status = WorkflowStatus::Approved;
    wf.approvedBy = actor.id;
    wf.approvedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    return touchWorkflow(wf, actor, QStringLiteral("approve"), QString(), error);
}

bool ReviewService::reopen(const User& actor, qint64 imageId, const QString& comment, QString* error)
{
    const ImageActions actions = actionsFor(actor, imageId);
    if (!actions.canReopen) {
        setError(error, QStringLiteral("Only an adjudicator or administrator can reopen an approved image"));
        return false;
    }
    if (comment.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A reason is required to reopen an approved image"));
        return false;
    }
    ImageWorkflow wf = m_reviews.workflow(imageId);
    wf.status = WorkflowStatus::Returned;
    wf.approvedBy.reset();
    wf.approvedAt.clear();
    return touchWorkflow(wf, actor, QStringLiteral("reopen"), comment.trimmed(), error);
}

QVector<DisagreementEntry> ReviewService::disagreements() const
{
    QVector<DisagreementEntry> out;
    for (qint64 id : m_reviews.annotationsWithDisagreement()) {
        const auto a = m_annotations.get(id);
        if (!a)
            continue;
        DisagreementEntry e;
        e.imageId = a->imageId;
        e.annotationId = id;
        e.reviews = m_reviews.reviews(id);
        e.status = a->deleted ? AnnotationReviewStatus::Pending : deriveReviewStatus(e.reviews, a->revision);
        out.push_back(e);
    }
    return out;
}

QVector<Annotation> ReviewService::referenceLabels(qint64 imageId) const
{
    QVector<Annotation> out;
    if (m_reviews.workflow(imageId).status != WorkflowStatus::Approved)
        return out;
    for (const Annotation& a : m_annotations.forImage(imageId))
        if (isIncludedInReference(reviewStatus(a)))
            out.push_back(a);
    return out;
}

} // namespace odontary::app
