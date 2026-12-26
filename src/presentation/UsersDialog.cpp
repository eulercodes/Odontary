#include "presentation/UsersDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace odontary::ui
{

using namespace odontary::domain;

namespace
{

QComboBox* roleCombo()
{
    auto* c = new QComboBox;
    for (Role r : {Role::Annotator, Role::Reviewer, Role::Adjudicator, Role::Admin})
        c->addItem(displayName(r), static_cast<int>(r));
    return c;
}

} // namespace

UsersDialog::UsersDialog(app::ReviewService& service, const User& actor, QWidget* parent)
    : QDialog(parent), m_service(service), m_actor(actor)
{
    setWindowTitle(tr("Project Users"));
    resize(560, 420);
    auto* note = new QLabel(tr(
        "Users are identity records used to attribute work and enforce independent review. They are not accounts: there are no "
        "passwords, and anyone who can open the project folder can choose any user."));
    note->setWordWrap(true);

    m_table = new QTableWidget(0, 3);
    m_table->setHorizontalHeaderLabels({tr("Username"), tr("Name"), tr("Role")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setVisible(false);

    m_username = new QLineEdit;
    m_username->setPlaceholderText(tr("lowercase, e.g. dr.rahimi"));
    m_displayName = new QLineEdit;
    m_role = roleCombo();
    auto* add = new QPushButton(tr("Add user"));
    auto* applyRoleButton = new QPushButton(tr("Set role of selected user"));
    const bool manage = canManage(actor.role);
    add->setEnabled(manage);
    applyRoleButton->setEnabled(manage);
    m_username->setEnabled(manage);
    m_displayName->setEnabled(manage);

    auto* form = new QFormLayout;
    form->addRow(tr("Username"), m_username);
    form->addRow(tr("Display name"), m_displayName);
    form->addRow(tr("Role"), m_role);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(add);
    buttons->addWidget(applyRoleButton);
    auto* close = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(close, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(note);
    layout->addWidget(m_table, 1);
    if (!manage)
        layout->addWidget(new QLabel(tr("Only an administrator can add users or change roles.")));
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addWidget(close);
    connect(add, &QPushButton::clicked, this, [this]() { addUser(); });
    connect(applyRoleButton, &QPushButton::clicked, this, [this]() { applyRole(); });
    reload();
}

void UsersDialog::reload()
{
    const auto users = m_service.users();
    m_table->setRowCount(static_cast<int>(users.size()));
    for (int i = 0; i < users.size(); ++i) {
        auto* name = new QTableWidgetItem(users[i].username);
        name->setData(Qt::UserRole, users[i].id);
        m_table->setItem(i, 0, name);
        m_table->setItem(i, 1, new QTableWidgetItem(users[i].displayName));
        m_table->setItem(i, 2, new QTableWidgetItem(displayName(users[i].role)));
    }
    m_table->resizeColumnsToContents();
}

void UsersDialog::addUser()
{
    QString err;
    if (!m_service.createUser(m_actor, m_username->text().trimmed(), m_displayName->text(),
                              static_cast<Role>(m_role->currentData().toInt()), &err)) {
        QMessageBox::warning(this, tr("Cannot add user"), err);
        return;
    }
    m_username->clear();
    m_displayName->clear();
    reload();
}

void UsersDialog::applyRole()
{
    const int row = m_table->currentRow();
    if (row < 0)
        return;
    const qint64 id = m_table->item(row, 0)->data(Qt::UserRole).toLongLong();
    QString err;
    if (!m_service.changeRole(m_actor, id, static_cast<Role>(m_role->currentData().toInt()), &err))
        QMessageBox::warning(this, tr("Cannot change role"), err);
    reload();
}

AssignDialog::AssignDialog(const QVector<User>& users, const ImageWorkflow& current, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Assign Image"));
    m_annotator = new QComboBox;
    m_reviewer = new QComboBox;
    m_annotator->addItem(tr("— none —"), 0);
    m_reviewer->addItem(tr("— none —"), 0);
    for (const User& u : users) {
        if (canAnnotate(u.role))
            m_annotator->addItem(QStringLiteral("%1 (%2)").arg(u.displayName, u.username), u.id);
        if (canReview(u.role))
            m_reviewer->addItem(QStringLiteral("%1 (%2)").arg(u.displayName, u.username), u.id);
    }
    m_annotator->setCurrentIndex(m_annotator->findData(current.annotatorId.value_or(0)));
    m_reviewer->setCurrentIndex(m_reviewer->findData(current.reviewerId.value_or(0)));
    auto* form = new QFormLayout;
    form->addRow(tr("Annotator"), m_annotator);
    form->addRow(tr("Independent reviewer"), m_reviewer);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel(tr("The reviewer must be a different person from every annotator of the image.")));
    layout->addWidget(buttons);
}

std::optional<qint64> AssignDialog::annotatorId() const
{
    const qint64 id = m_annotator->currentData().toLongLong();
    return id == 0 ? std::nullopt : std::optional<qint64>(id);
}

std::optional<qint64> AssignDialog::reviewerId() const
{
    const qint64 id = m_reviewer->currentData().toLongLong();
    return id == 0 ? std::nullopt : std::optional<qint64>(id);
}

} // namespace odontary::ui
