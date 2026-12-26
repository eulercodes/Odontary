#pragma once

#include "application/ReviewService.h"

#include <QDialog>
#include <functional>

namespace odontary::ui
{

class DisagreementsDialog : public QDialog
{
    Q_OBJECT
  public:
    DisagreementsDialog(const QVector<app::DisagreementEntry>& entries, const std::function<QString(qint64)>& imageName,
                        QWidget* parent = nullptr);
};

} // namespace odontary::ui
