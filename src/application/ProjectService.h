#pragma once

#include "domain/ImageRecord.h"
#include "infrastructure/Database.h"

#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>
#include <optional>

namespace odontary::app
{

class ProjectService
{
  public:
    using ProgressCallback = std::function<bool(int done, int total)>;

    bool create(const QString& parentDirectory, const QString& name, QString* error);
    bool open(const QString& projectDirectory, QString* error);
    void close();
    bool isOpen() const;

    QString name() const { return m_name; }
    QString rootPath() const { return m_root; }
    QString absolutePath(const QString& relativePath) const;

    QVector<domain::ImportResult> importPaths(const QStringList& paths, const ProgressCallback& progress = {});
    QVector<domain::ImageRecord> listImages(QString* error = nullptr) const;
    std::optional<domain::ImageRecord> image(qint64 id) const;
    int imageCount() const;

    bool backup(QString* backupFile, QString* error);
    bool restoreBackup(const QString& backupFile, QString* error);

    infra::Database& database() { return m_db; }

    static QString projectDatabaseFileName();
    static QString localActor();
    static QStringList expandPaths(const QStringList& paths);

  private:
    bool initialiseLayout(QString* error);

    infra::Database m_db;
    QString m_root;
    QString m_name;
};

} // namespace odontary::app
