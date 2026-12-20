#pragma once

#include <QImage>
#include <QString>
#include <QStringList>

namespace odontary::infra
{

struct DicomInfo {
    QImage display;
    QString modality;
    QStringList identifyingTagsPresent;
    bool burnedInAnnotationDeclared = false;
};

bool dicomSupported();
bool readDicom(const QString& path, DicomInfo* info, QString* error);

} // namespace odontary::infra
