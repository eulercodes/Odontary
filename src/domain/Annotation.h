#pragma once

#include "domain/Geometry.h"

#include <QString>
#include <QStringList>
#include <QtGlobal>

#include <optional>

namespace odontary::domain
{

enum class DiseaseCategory { Caries, ImpactedTooth, PeriapicalLesion };
enum class FindingStatus { Present, Absent, Uncertain };
enum class Confidence { Unspecified, Low, Medium, High };

QString toString(DiseaseCategory value);
QString toString(FindingStatus value);
QString toString(Confidence value);
std::optional<DiseaseCategory> categoryFromString(const QString& text);
std::optional<FindingStatus> findingStatusFromString(const QString& text);
std::optional<Confidence> confidenceFromString(const QString& text);

struct Annotation {
    qint64 id = 0;
    qint64 imageId = 0;
    DiseaseCategory category = DiseaseCategory::Caries;
    std::optional<int> toothFdi;
    std::optional<int> quadrant;
    FindingStatus status = FindingStatus::Present;
    std::optional<Geometry> geometry;
    Confidence confidence = Confidence::Unspecified;
    QString notes;
    QString annotator;
    int imageWidth = 0;
    int imageHeight = 0;
    QString createdAt;
    QString modifiedAt;
    int revision = 0;
    bool deleted = false;
};

Annotation normalized(Annotation annotation);
QStringList validate(const Annotation& annotation);

} // namespace odontary::domain
