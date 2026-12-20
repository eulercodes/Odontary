#include "domain/ImageRecord.h"

namespace odontary::domain
{

QString toString(QualityStatus status)
{
    switch (status) {
    case QualityStatus::Ok:
        return QStringLiteral("ok");
    case QualityStatus::LowResolution:
        return QStringLiteral("low_resolution");
    case QualityStatus::LowContrast:
        return QStringLiteral("low_contrast");
    case QualityStatus::TooDark:
        return QStringLiteral("too_dark");
    case QualityStatus::TooBright:
        return QStringLiteral("too_bright");
    case QualityStatus::Unknown:
        break;
    }
    return QStringLiteral("unknown");
}

QualityStatus qualityFromString(const QString& text)
{
    for (auto s : {QualityStatus::Ok, QualityStatus::LowResolution, QualityStatus::LowContrast, QualityStatus::TooDark,
                   QualityStatus::TooBright}) {
        if (toString(s) == text)
            return s;
    }
    return QualityStatus::Unknown;
}

} // namespace odontary::domain
