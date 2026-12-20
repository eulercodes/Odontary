#include "infrastructure/Hashing.h"

#include <QCryptographicHash>
#include <QFile>

namespace odontary::infra
{

QString sha256OfFile(const QString& path, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        if (error)
            *error = QStringLiteral("Failed to read file while hashing");
        return {};
    }
    return QString::fromLatin1(hash.result().toHex());
}

} // namespace odontary::infra
