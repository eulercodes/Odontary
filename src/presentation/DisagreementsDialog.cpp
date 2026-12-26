#include "presentation/DisagreementsDialog.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QTableWidget>
#include <QVBoxLayout>

namespace odontary::ui
{

using namespace odontary::domain;

DisagreementsDialog::DisagreementsDialog(const QVector<app::DisagreementEntry>& entries,
                                         const std::function<QString(qint64)>& imageName, QWidget* parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("disagreementsDialog"));
    setWindowTitle(tr("Disagreements"));
    resize(900, 420);
    auto* table = new QTableWidget(static_cast<int>(entries.size()), 6);
    table->setObjectName(QStringLiteral("disagreementsTable"));
    table->setHorizontalHeaderLabels(
        {tr("Image"), tr("Annotation"), tr("Current status"), tr("Last decision"), tr("By"), tr("Comment")});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    for (int i = 0; i < entries.size(); ++i) {
        const app::DisagreementEntry& e = entries[i];
        const Review last = e.reviews.isEmpty() ? Review{} : e.reviews.last();
        table->setItem(i, 0, new QTableWidgetItem(QStringLiteral("#%1 %2").arg(e.imageId).arg(imageName(e.imageId))));
        table->setItem(i, 1, new QTableWidgetItem(QStringLiteral("#%1").arg(e.annotationId)));
        table->setItem(i, 2, new QTableWidgetItem(displayName(e.status)));
        table->setItem(i, 3, new QTableWidgetItem(displayName(last.decision)));
        table->setItem(i, 4, new QTableWidgetItem(last.reviewer));
        table->setItem(i, 5, new QTableWidgetItem(last.comment));
    }
    table->resizeColumnsToContents();
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(table);
    layout->addWidget(buttons);
}

} // namespace odontary::ui
