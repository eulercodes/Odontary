#pragma once

#include "domain/Annotation.h"
#include "infrastructure/AnnotationRepository.h"

#include <QVector>

#include <functional>
#include <optional>

namespace odontary::app
{

class AnnotationService
{
  public:
    using EditGuard = std::function<bool(qint64 imageId, QString* reason)>;

    AnnotationService(infra::AnnotationRepository& repository, QString actor);

    void setActor(const QString& actor);
    void setEditGuard(EditGuard guard);

    std::optional<qint64> create(const domain::Annotation& annotation, QString* error);
    bool update(const domain::Annotation& annotation, QString* error);
    bool remove(qint64 id, QString* error);

    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    bool undo(QString* error);
    bool redo(QString* error);
    void clearHistory();

  private:
    struct Command {
        qint64 id = 0;
        std::optional<domain::Annotation> before;
        std::optional<domain::Annotation> after;
    };

    bool allowed(qint64 imageId, QString* error) const;
    bool applyState(qint64 id, const std::optional<domain::Annotation>& state, QString* error);

    infra::AnnotationRepository& m_repo;
    QString m_actor;
    EditGuard m_guard;
    QVector<Command> m_undo;
    QVector<Command> m_redo;
};

} // namespace odontary::app
