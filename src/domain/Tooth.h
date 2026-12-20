#pragma once

#include <QString>
#include <QVector>

#include <optional>

namespace odontary::domain
{

enum class ToothStatus { Present, Missing, Uncertain, NotAssessable };

QString toString(ToothStatus status);
std::optional<ToothStatus> toothStatusFromString(const QString& text);

namespace fdi
{

bool isValid(int number);
int quadrant(int number);
int position(int number);
bool isUpperJaw(int number);
QVector<int> permanentTeeth();
QString displayName(int number);

} // namespace fdi

} // namespace odontary::domain
