#pragma once

#include <QSqlDatabase>
#include <QString>

namespace odontary::infra
{

class Database
{
  public:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool open(const QString& filePath, QString* error);
    void close();
    bool isOpen() const;
    QSqlDatabase handle() const;
    int schemaVersion() const;
    bool backupTo(const QString& destinationFile, QString* error);

    static int latestSchemaVersion();

  private:
    bool migrate(QString* error);
    void dropConnection();

    QString m_connection;
};

} // namespace odontary::infra
