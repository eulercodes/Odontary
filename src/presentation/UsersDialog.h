#pragma once

#include "application/ReviewService.h"

#include <QDialog>

class QComboBox;
class QLineEdit;
class QTableWidget;

namespace odontary::ui
{

class UsersDialog : public QDialog
{
    Q_OBJECT
  public:
    UsersDialog(app::ReviewService& service, const domain::User& actor, QWidget* parent = nullptr);

  private:
    void reload();
    void addUser();
    void applyRole();

    app::ReviewService& m_service;
    domain::User m_actor;
    QTableWidget* m_table;
    QLineEdit* m_username;
    QLineEdit* m_displayName;
    QComboBox* m_role;
};

class AssignDialog : public QDialog
{
    Q_OBJECT
  public:
    AssignDialog(const QVector<domain::User>& users, const domain::ImageWorkflow& current, QWidget* parent = nullptr);

    std::optional<qint64> annotatorId() const;
    std::optional<qint64> reviewerId() const;

  private:
    QComboBox* m_annotator;
    QComboBox* m_reviewer;
};

} // namespace odontary::ui
