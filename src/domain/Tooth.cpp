#include "domain/Tooth.h"

namespace odontary::domain
{

QString toString(ToothStatus status)
{
    switch (status) {
    case ToothStatus::Present:
        return QStringLiteral("present");
    case ToothStatus::Missing:
        return QStringLiteral("missing");
    case ToothStatus::Uncertain:
        return QStringLiteral("uncertain");
    case ToothStatus::NotAssessable:
        return QStringLiteral("not_assessable");
    }
    return QStringLiteral("uncertain");
}

std::optional<ToothStatus> toothStatusFromString(const QString& text)
{
    for (auto s : {ToothStatus::Present, ToothStatus::Missing, ToothStatus::Uncertain, ToothStatus::NotAssessable}) {
        if (toString(s) == text)
            return s;
    }
    return std::nullopt;
}

namespace fdi
{

bool isValid(int number)
{
    const int q = number / 10;
    const int p = number % 10;
    return number > 0 && q >= 1 && q <= 4 && p >= 1 && p <= 8;
}

int quadrant(int number)
{
    return isValid(number) ? number / 10 : 0;
}

int position(int number)
{
    return isValid(number) ? number % 10 : 0;
}

bool isUpperJaw(int number)
{
    const int q = quadrant(number);
    return q == 1 || q == 2;
}

QVector<int> permanentTeeth()
{
    QVector<int> teeth;
    for (int q = 1; q <= 4; ++q)
        for (int p = 1; p <= 8; ++p)
            teeth.push_back(q * 10 + p);
    return teeth;
}

QString displayName(int number)
{
    if (!isValid(number))
        return QStringLiteral("Invalid tooth");
    static const char* quadrants[] = {"", "Upper right", "Upper left", "Lower left", "Lower right"};
    static const char* names[] = {"",
                                  "central incisor",
                                  "lateral incisor",
                                  "canine",
                                  "first premolar",
                                  "second premolar",
                                  "first molar",
                                  "second molar",
                                  "third molar"};
    return QStringLiteral("%1 %2 (%3)")
        .arg(QLatin1String(quadrants[quadrant(number)]), QLatin1String(names[position(number)]))
        .arg(number);
}

} // namespace fdi

} // namespace odontary::domain
