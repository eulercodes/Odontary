#include "application/AnnotationService.h"

namespace odontary::app
{

using namespace odontary::domain;

AnnotationService::AnnotationService(infra::AnnotationRepository& repository, QString actor)
    : m_repo(repository), m_actor(std::move(actor))
{
}

void AnnotationService::setActor(const QString& actor)
{
    m_actor = actor;
}

void AnnotationService::setEditGuard(EditGuard guard)
{
    m_guard = std::move(guard);
}

bool AnnotationService::allowed(qint64 imageId, QString* error) const
{
    return !m_guard || m_guard(imageId, error);
}

std::optional<qint64> AnnotationService::create(const Annotation& annotation, QString* error)
{
    if (!allowed(annotation.imageId, error))
        return std::nullopt;
    Annotation a = annotation;
    a.annotator = m_actor;
    const auto id = m_repo.create(a, error);
    if (!id)
        return std::nullopt;
    m_undo.push_back({*id, std::nullopt, m_repo.get(*id)});
    m_redo.clear();
    return id;
}

bool AnnotationService::update(const Annotation& annotation, QString* error)
{
    const auto before = m_repo.get(annotation.id);
    if (!before) {
        if (error)
            *error = QStringLiteral("Annotation %1 does not exist").arg(annotation.id);
        return false;
    }
    if (!allowed(before->imageId, error))
        return false;
    if (!m_repo.update(annotation, annotation.revision, m_actor, error))
        return false;
    m_undo.push_back({annotation.id, before, m_repo.get(annotation.id)});
    m_redo.clear();
    return true;
}

bool AnnotationService::remove(qint64 id, QString* error)
{
    const auto before = m_repo.get(id);
    if (!before) {
        if (error)
            *error = QStringLiteral("Annotation %1 does not exist").arg(id);
        return false;
    }
    if (!allowed(before->imageId, error))
        return false;
    if (!m_repo.remove(id, before->revision, m_actor, error))
        return false;
    m_undo.push_back({id, before, std::nullopt});
    m_redo.clear();
    return true;
}

bool AnnotationService::applyState(qint64 id, const std::optional<Annotation>& state, QString* error)
{
    const auto current = m_repo.get(id);
    if (!current) {
        if (error)
            *error = QStringLiteral("Annotation %1 no longer exists").arg(id);
        return false;
    }
    if (!allowed(current->imageId, error))
        return false;
    if (!state) {
        if (current->deleted)
            return true;
        return m_repo.remove(id, current->revision, m_actor, error);
    }
    Annotation target = *state;
    target.id = id;
    return current->deleted ? m_repo.restore(target, current->revision, m_actor, error)
                            : m_repo.update(target, current->revision, m_actor, error);
}

bool AnnotationService::undo(QString* error)
{
    if (m_undo.isEmpty())
        return false;
    const Command c = m_undo.back();
    if (!applyState(c.id, c.before, error))
        return false;
    m_undo.pop_back();
    m_redo.push_back(c);
    return true;
}

bool AnnotationService::redo(QString* error)
{
    if (m_redo.isEmpty())
        return false;
    const Command c = m_redo.back();
    if (!applyState(c.id, c.after, error))
        return false;
    m_redo.pop_back();
    m_undo.push_back(c);
    return true;
}

void AnnotationService::clearHistory()
{
    m_undo.clear();
    m_redo.clear();
}

} // namespace odontary::app
