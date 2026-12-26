#pragma once

#include <QObject>
#include <QString>
#include <QtGlobal>

#include <optional>

namespace odontary::domain
{

enum class Role { Annotator, Reviewer, Adjudicator, Admin };

QString toString(Role role);
QString displayName(Role role);
std::optional<Role> roleFromString(const QString& text);

bool canAnnotate(Role role);
bool canReview(Role role);
bool canAdjudicate(Role role);
bool canManage(Role role);

bool isValidUsername(const QString& username);

struct User {
    qint64 id = 0;
    QString username;
    QString displayName;
    Role role = Role::Annotator;
    QString createdAt;
};

} // namespace odontary::domain
