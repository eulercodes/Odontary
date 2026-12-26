#pragma once

#include "domain/Annotation.h"
#include "domain/User.h"
#include "domain/Workflow.h"
#include "infrastructure/AnnotationRepository.h"
#include "infrastructure/ReviewRepository.h"

#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>

#include <optional>

namespace odontary::app
{

enum class EditMode { None, Annotate, ReviewerEdit };

struct ImageActions {
    bool canAssign = false;
    bool canSubmit = false;
    bool canReview = false;
    bool canAdjudicate = false;
    bool canApprove = false;
    bool canReturn = false;
    bool canReopen = false;
    EditMode editMode = EditMode::None;
    QString editDeniedReason;
    QStringList approvalBlockers;
};

struct DisagreementEntry {
    qint64 imageId = 0;
    qint64 annotationId = 0;
    domain::AnnotationReviewStatus status = domain::AnnotationReviewStatus::Pending;
    QVector<domain::Review> reviews;
};

class ReviewService
{
  public:
    ReviewService(infra::ReviewRepository& reviews, infra::AnnotationRepository& annotations);

    std::optional<qint64> createUser(const domain::User& actor, const QString& username, const QString& displayName,
                                     domain::Role role, QString* error);
    bool changeRole(const domain::User& actor, qint64 userId, domain::Role role, QString* error);
    QVector<domain::User> users() const;
    std::optional<domain::User> userByName(const QString& username) const;
    std::optional<domain::User> user(qint64 id) const;

    ImageActions actionsFor(const domain::User& actor, qint64 imageId) const;
    bool checkAnnotatorEdit(const domain::User& actor, qint64 imageId, QString* reason) const;

    bool assign(const domain::User& actor, qint64 imageId, std::optional<qint64> annotatorId, std::optional<qint64> reviewerId,
                QString* error);
    bool submitForReview(const domain::User& actor, qint64 imageId, QString* error);
    bool decide(const domain::User& actor, qint64 annotationId, domain::ReviewDecision decision, const QString& comment,
                QString* error);
    bool editAsReviewer(const domain::User& actor, const domain::Annotation& edited, const QString& comment, QString* error);
    bool adjudicate(const domain::User& actor, qint64 annotationId, bool upholdAnnotation, const QString& comment,
                    QString* error);
    bool returnToAnnotator(const domain::User& actor, qint64 imageId, const QString& comment, QString* error);
    bool approve(const domain::User& actor, qint64 imageId, QString* error);
    bool reopen(const domain::User& actor, qint64 imageId, const QString& comment, QString* error);

    domain::ImageWorkflow workflow(qint64 imageId) const;
    QMap<qint64, domain::ImageWorkflow> workflows() const;
    domain::AnnotationReviewStatus reviewStatus(const domain::Annotation& annotation) const;
    QMap<qint64, domain::AnnotationReviewStatus> reviewStatuses(qint64 imageId) const;
    QVector<domain::Review> history(qint64 annotationId) const;
    QVector<DisagreementEntry> disagreements() const;
    QVector<domain::Annotation> referenceLabels(qint64 imageId) const;

  private:
    QSet<QString> annotatorsOf(qint64 imageId) const;
    QStringList approvalBlockers(qint64 imageId) const;
    bool touchWorkflow(domain::ImageWorkflow workflow, const domain::User& actor, const QString& action, const QString& detail,
                       QString* error);
    void markInReview(const domain::User& actor, qint64 imageId);

    infra::ReviewRepository& m_reviews;
    infra::AnnotationRepository& m_annotations;
};

} // namespace odontary::app
