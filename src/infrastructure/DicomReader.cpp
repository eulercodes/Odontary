#include "infrastructure/DicomReader.h"

#ifdef ODONTARY_WITH_DCMTK
#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dctk.h"
#include "dcmtk/dcmimgle/dcmimage.h"
#endif

namespace odontary::infra
{

#ifdef ODONTARY_WITH_DCMTK

bool dicomSupported()
{
    return true;
}

bool readDicom(const QString& path, DicomInfo* info, QString* error)
{
    const QByteArray native = path.toLocal8Bit();
    DcmFileFormat file;
    OFCondition status = file.loadFile(native.constData());
    if (status.bad()) {
        if (error)
            *error = QStringLiteral("Invalid DICOM file: %1").arg(QString::fromLatin1(status.text()));
        return false;
    }
    DcmDataset* dataset = file.getDataset();

    OFString text;
    if (dataset->findAndGetOFString(DCM_Modality, text).good())
        info->modality = QString::fromLatin1(text.c_str());
    if (dataset->findAndGetOFString(DCM_BurnedInAnnotation, text).good())
        info->burnedInAnnotationDeclared = QString::fromLatin1(text.c_str()).trimmed().toUpper() == QLatin1String("YES");

    static const DcmTagKey identifying[] = {
        DCM_PatientName,
        DCM_PatientID,
        DCM_PatientBirthDate,
        DCM_PatientAddress,
        DCM_OtherPatientNames,
        DCM_InstitutionName,
        DCM_ReferringPhysicianName,
        DCM_AccessionNumber,
        DCM_PerformingPhysicianName,
        DCM_OperatorsName,
    };
    for (const DcmTagKey& key : identifying) {
        if (dataset->tagExistsWithValue(key))
            info->identifyingTagsPresent << QString::fromLatin1(DcmTag(key).getTagName());
    }

    DicomImage image(native.constData());
    if (image.getStatus() != EIS_Normal) {
        if (error)
            *error = QStringLiteral("Cannot decode DICOM pixel data: %1")
                         .arg(QString::fromLatin1(DicomImage::getString(image.getStatus())));
        return false;
    }
    if (!image.isMonochrome()) {
        if (error)
            *error = QStringLiteral("Only monochrome DICOM images are supported");
        return false;
    }
    if (image.getFrameCount() != 1) {
        if (error)
            *error = QStringLiteral("Multi-frame DICOM images are not supported");
        return false;
    }
    image.setPolarity(EPP_Normal);
    image.setMinMaxWindow();
    const int w = static_cast<int>(image.getWidth());
    const int h = static_cast<int>(image.getHeight());
    const void* pixels = image.getOutputData(8);
    if (!pixels || w <= 0 || h <= 0) {
        if (error)
            *error = QStringLiteral("DICOM pixel data could not be rendered");
        return false;
    }
    QImage out(w, h, QImage::Format_Grayscale8);
    for (int y = 0; y < h; ++y)
        memcpy(out.scanLine(y), static_cast<const uchar*>(pixels) + static_cast<size_t>(y) * w, static_cast<size_t>(w));
    info->display = out;
    return true;
}

#else

bool dicomSupported()
{
    return false;
}

bool readDicom(const QString&, DicomInfo*, QString* error)
{
    if (error)
        *error = QStringLiteral("This build of Odontary was compiled without DCMTK; DICOM import is unavailable");
    return false;
}

#endif

} // namespace odontary::infra
