#pragma once

#include <QString>

namespace odontary::infra
{

QString sha256OfFile(const QString& path, QString* error = nullptr);

}
