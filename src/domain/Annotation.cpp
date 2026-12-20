#include "domain/Annotation.h"

#include "domain/Tooth.h"

namespace odontary::domain
{

QString toString(DiseaseCategory value)
{
    switch (value) {
    case DiseaseCategory::Caries:
        return QStringLiteral("caries");
    case DiseaseCategory::ImpactedTooth:
        return QStringLiteral("impacted_tooth");
    case DiseaseCategory::PeriapicalLesion:
        return QStringLiteral("periapical_lesion");
    }
    return {};
}

QString toString(FindingStatus value)
{
    switch (value) {
    case FindingStatus::Present:
        return QStringLiteral("present");
    case FindingStatus::Absent:
        return QStringLiteral("absent");
    case FindingStatus::Uncertain:
        return QStringLiteral("uncertain");
    }
    return {};
}

QString toString(Confidence value)
{
    switch (value) {
    case Confidence::Unspecified:
        return QStringLiteral("unspecified");
    case Confidence::Low:
        return QStringLiteral("low");
    case Confidence::Medium:
        return QStringLiteral("medium");
    case Confidence::High:
        return QStringLiteral("high");
    }
    return {};
}

std::optional<DiseaseCategory> categoryFromString(const QString& text)
{
    for (auto v : {DiseaseCategory::Caries, DiseaseCategory::ImpactedTooth, DiseaseCategory::PeriapicalLesion})
        if (toString(v) == text)
            return v;
    return std::nullopt;
}

std::optional<FindingStatus> findingStatusFromString(const QString& text)
{
    for (auto v : {FindingStatus::Present, FindingStatus::Absent, FindingStatus::Uncertain})
        if (toString(v) == text)
            return v;
    return std::nullopt;
}

std::optional<Confidence> confidenceFromString(const QString& text)
{
    for (auto v : {Confidence::Unspecified, Confidence::Low, Confidence::Medium, Confidence::High})
        if (toString(v) == text)
            return v;
    return std::nullopt;
}

Annotation normalized(Annotation a)
{
    if (a.toothFdi && fdi::isValid(*a.toothFdi) && !a.quadrant)
        a.quadrant = fdi::quadrant(*a.toothFdi);
    a.notes = a.notes.trimmed();
    if (a.notes.isNull())
        a.notes = QString::fromLatin1("");
    return a;
}

QStringList validate(const Annotation& a)
{
    QStringList problems;
    if (a.imageId <= 0)
        problems << QStringLiteral("Annotation must reference an image");
    if (a.annotator.trimmed().isEmpty())
        problems << QStringLiteral("Annotator must not be empty");
    if (a.toothFdi && !fdi::isValid(*a.toothFdi))
        problems << QStringLiteral("Invalid FDI tooth number %1").arg(*a.toothFdi);
    if (a.quadrant && (*a.quadrant < 1 || *a.quadrant > 4))
        problems << QStringLiteral("Quadrant must be between 1 and 4");
    if (a.toothFdi && a.quadrant && fdi::isValid(*a.toothFdi) && fdi::quadrant(*a.toothFdi) != *a.quadrant)
        problems << QStringLiteral("Quadrant %1 does not match tooth %2").arg(*a.quadrant).arg(*a.toothFdi);

    switch (a.status) {
    case FindingStatus::Present: {
        QString err;
        if (!a.geometry)
            problems << QStringLiteral("A present finding requires geometry");
        else if (!isValid(*a.geometry, &err))
            problems << err;
        break;
    }
    case FindingStatus::Absent:
        if (a.geometry)
            problems << QStringLiteral("An absent finding must not carry geometry");
        break;
    case FindingStatus::Uncertain: {
        QString err;
        if (a.geometry && !isValid(*a.geometry, &err))
            problems << err;
        break;
    }
    }
    return problems;
}

} // namespace odontary::domain
