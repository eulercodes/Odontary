#pragma once

#include "domain/User.h"
#include "domain/Workflow.h"
#include "infrastructure/Database.h"

#include <QMap>
#include <QVector>

#include <optional>

namespace odontary::infra
{

class ReviewRepository
{
  public:
    explicit ReviewRepository(Database& database);

    std::optional<qint64> createUser(const QString& username, const QString& displayName, domain::Role role, const QString& actor,
                                     QString* error);
    bool setUserRole(qint64 id, domain::Role role, const QString& actor, QString* error);
    std::optional<domain::User> user(qint64 id) const;
    std::optional<domain::User> userByName(const QString& username) const;
    QVector<domain::User> users() const;

    domain::ImageWorkflow workflow(qint64 imageId) const;
    QMap<qint64, domain::ImageWorkflow> workflows() const;
    bool saveWorkflow(const domain::ImageWorkflow& workflow, const QString& actor, const QString& action, const QString& detail,
                      QString* error);

    std::optional<qint64> addReview(const domain::Review& review, QString* error);
    QVector<domain::Review> reviews(qint64 annotationId) const;
    QVector<qint64> annotationsWithDisagreement() const;

    bool audit(const QString& actor, const QString& action, const QString& entity, qint64 entityId, const QString& detail,
               QString* error);

  private:
    Database& m_db;
};

} // namespace odontary::infra
