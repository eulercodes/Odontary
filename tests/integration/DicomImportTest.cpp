#include "TestSupport.h"
#include "application/ProjectService.h"
#include "infrastructure/DicomReader.h"
#include "infrastructure/Hashing.h"

#include <QFileInfo>
#include <QDir>
#include <QTemporaryDir>
#include <gtest/gtest.h>

#ifdef ODONTARY_WITH_DCMTK
#include "dcmtk/config/osconfig.h"
#include "dcmtk/dcmdata/dctk.h"
#endif

using namespace odontary;

#ifdef ODONTARY_WITH_DCMTK

namespace
{

bool writeSyntheticDicom(const QString& path, int rows, int cols, bool withPatientName)
{
    DcmFileFormat file;
    DcmDataset* ds = file.getDataset();
    ds->putAndInsertString(DCM_SOPClassUID, UID_SecondaryCaptureImageStorage);
    ds->putAndInsertString(DCM_SOPInstanceUID, "1.2.826.0.1.3680043.10.9999.1");
    ds->putAndInsertString(DCM_Modality, "PX");
    if (withPatientName)
        ds->putAndInsertString(DCM_PatientName, "SYNTHETIC^FICTIONAL");
    ds->putAndInsertString(DCM_PhotometricInterpretation, "MONOCHROME2");
    ds->putAndInsertUint16(DCM_SamplesPerPixel, 1);
    ds->putAndInsertUint16(DCM_Rows, static_cast<Uint16>(rows));
    ds->putAndInsertUint16(DCM_Columns, static_cast<Uint16>(cols));
    ds->putAndInsertUint16(DCM_BitsAllocated, 8);
    ds->putAndInsertUint16(DCM_BitsStored, 8);
    ds->putAndInsertUint16(DCM_HighBit, 7);
    ds->putAndInsertUint16(DCM_PixelRepresentation, 0);
    std::vector<Uint8> pixels(static_cast<size_t>(rows) * cols);
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
            pixels[static_cast<size_t>(y) * cols + x] = static_cast<Uint8>((x * 255 / cols + y) % 256);
    ds->putAndInsertUint8Array(DCM_PixelData, pixels.data(), pixels.size());
    QDir().mkpath(QFileInfo(path).absolutePath());
    return file.saveFile(path.toLocal8Bit().constData(), EXS_LittleEndianExplicit).good();
}

} // namespace

TEST(DicomImport, ImportsSyntheticDicomAndFlagsIdentifiers)
{
    ASSERT_TRUE(infra::dicomSupported());
    QTemporaryDir dir;
    const QString dcm = dir.filePath(QStringLiteral("src/synthetic.dcm"));
    ASSERT_TRUE(writeSyntheticDicom(dcm, 600, 1200, true));

    app::ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    const auto results = p.importPaths({dcm});
    ASSERT_EQ(results.size(), 1);
    ASSERT_EQ(results[0].status, domain::ImportResult::Status::Imported) << results[0].message.toStdString();

    const auto rec = p.image(results[0].imageId);
    ASSERT_TRUE(rec.has_value());
    EXPECT_EQ(rec->format, QStringLiteral("DICOM"));
    EXPECT_EQ(rec->width, 1200);
    EXPECT_EQ(rec->height, 600);
    EXPECT_TRUE(rec->dicomIdentifiersPresent);
    EXPECT_NE(rec->originalPath, rec->displayPath);
    EXPECT_TRUE(QFileInfo(p.absolutePath(rec->displayPath)).isFile());
    EXPECT_EQ(infra::sha256OfFile(p.absolutePath(rec->originalPath)), infra::sha256OfFile(dcm));
}

TEST(DicomImport, NoIdentifyingTagsNotFlagged)
{
    QTemporaryDir dir;
    const QString dcm = dir.filePath(QStringLiteral("src/clean.dcm"));
    ASSERT_TRUE(writeSyntheticDicom(dcm, 600, 1200, false));
    app::ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    const auto results = p.importPaths({dcm});
    ASSERT_EQ(results.size(), 1);
    ASSERT_EQ(results[0].status, domain::ImportResult::Status::Imported) << results[0].message.toStdString();
    EXPECT_FALSE(p.image(results[0].imageId)->dicomIdentifiersPresent);
}

TEST(DicomImport, CorruptDicomFailsCleanly)
{
    QTemporaryDir dir;
    QByteArray bytes(128, '\0');
    bytes += "DICM";
    bytes += QByteArray(64, '\x7f');
    const QString dcm = dir.filePath(QStringLiteral("src/bad.dcm"));
    ASSERT_TRUE(support::writeBytes(dcm, bytes));
    app::ProjectService p;
    ASSERT_TRUE(p.create(dir.path(), QStringLiteral("P"), nullptr));
    const auto results = p.importPaths({dcm});
    ASSERT_EQ(results.size(), 1);
    EXPECT_EQ(results[0].status, domain::ImportResult::Status::Failed);
    EXPECT_EQ(p.imageCount(), 0);
}

#else

TEST(DicomImport, ReportsUnavailableWithoutDcmtk)
{
    EXPECT_FALSE(infra::dicomSupported());
}

#endif
