#pragma once

#include <QString>
#include <QtGlobal>

namespace odontary::domain
{

enum class QualityStatus { Unknown, Ok, LowResolution, LowContrast, TooDark, TooBright };

QString toString(QualityStatus status);
QualityStatus qualityFromString(const QString& text);

struct ImageRecord {
    qint64 id = 0;
    QString sha256;
    QString originalName;
    QString format;
    QString originalPath;
    QString displayPath;
    int width = 0;
    int height = 0;
    qint64 sizeBytes = 0;
    QualityStatus quality = QualityStatus::Unknown;
    QString importedAtUtc;
    bool dicomIdentifiersPresent = false;
    bool burnedInTextReviewed = false;
};

struct ImportResult {
    enum class Status { Imported, Duplicate, Failed };

    Status status = Status::Failed;
    QString source;
    qint64 imageId = 0;
    QString message;
};

} // namespace odontary::domain
