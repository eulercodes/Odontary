#pragma once

#include "domain/ImageRecord.h"
#include "infrastructure/Database.h"

#include <QImage>
#include <QString>
#include <QStringList>

namespace odontary::infra
{

class ImageImporter
{
  public:
    ImageImporter(Database& database, QString projectRoot);

    domain::ImportResult importFile(const QString& path, const QString& actor);

    static QStringList supportedExtensions();
    static domain::QualityStatus assessQuality(const QImage& image);

  private:
    Database& m_db;
    QString m_root;
};

} // namespace odontary::infra
