#pragma once

#include "domain/Annotation.h"
#include "domain/Tooth.h"
#include "infrastructure/Database.h"

#include <QMap>
#include <QVector>

#include <optional>

namespace odontary::infra
{

struct AnnotationRevision {
    int revision = 0;
    QString changeType;
    QString changedAt;
    QString changedBy;
    domain::Annotation snapshot;
};

class AnnotationRepository
{
  public:
    explicit AnnotationRepository(Database& database);

    std::optional<qint64> create(const domain::Annotation& annotation, QString* error);
    bool update(const domain::Annotation& annotation, int expectedRevision, const QString& actor, QString* error);
    bool remove(qint64 id, int expectedRevision, const QString& actor, QString* error);
    bool restore(const domain::Annotation& state, int expectedRevision, const QString& actor, QString* error);

    std::optional<domain::Annotation> get(qint64 id) const;
    QVector<domain::Annotation> forImage(qint64 imageId, std::optional<int> toothFdi = std::nullopt) const;
    QVector<AnnotationRevision> history(qint64 id) const;

    bool setToothStatus(qint64 imageId, int toothFdi, domain::ToothStatus status, const QString& actor, QString* error);
    QMap<int, domain::ToothStatus> toothStatuses(qint64 imageId) const;

  private:
    bool writeRevision(qint64 id, const QString& changeType, const QString& actor, QString* error);
    bool audit(const QString& actor, const QString& action, qint64 entityId, const QString& entity, QString* error);

    Database& m_db;
};

} // namespace odontary::infra
