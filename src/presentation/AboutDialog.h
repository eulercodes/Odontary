#pragma once

#include <QDialog>

namespace odontary::ui
{

class AboutDialog : public QDialog
{
    Q_OBJECT
  public:
    explicit AboutDialog(QWidget* parent = nullptr);
};

} // namespace odontary::ui
