#include "domain/User.h"

#include <QRegularExpression>

namespace odontary::domain
{

QString toString(Role role)
{
    switch (role) {
    case Role::Annotator:
        return QStringLiteral("annotator");
    case Role::Reviewer:
        return QStringLiteral("reviewer");
    case Role::Adjudicator:
        return QStringLiteral("adjudicator");
    case Role::Admin:
        return QStringLiteral("admin");
    }
    return {};
}

QString displayName(Role role)
{
    switch (role) {
    case Role::Annotator:
        return QObject::tr("Annotator");
    case Role::Reviewer:
        return QObject::tr("Reviewer");
    case Role::Adjudicator:
        return QObject::tr("Adjudicator");
    case Role::Admin:
        return QObject::tr("Administrator");
    }
    return {};
}

std::optional<Role> roleFromString(const QString& text)
{
    for (Role r : {Role::Annotator, Role::Reviewer, Role::Adjudicator, Role::Admin})
        if (toString(r) == text)
            return r;
    return std::nullopt;
}

bool canAnnotate(Role role)
{
    return role == Role::Annotator || role == Role::Admin;
}

bool canReview(Role role)
{
    return role == Role::Reviewer || role == Role::Adjudicator || role == Role::Admin;
}

bool canAdjudicate(Role role)
{
    return role == Role::Adjudicator || role == Role::Admin;
}

bool canManage(Role role)
{
    return role == Role::Admin;
}

bool isValidUsername(const QString& username)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z0-9][a-z0-9._-]{1,31}$"));
    return pattern.match(username).hasMatch();
}

} // namespace odontary::domain
