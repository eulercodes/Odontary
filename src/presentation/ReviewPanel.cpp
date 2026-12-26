#include "presentation/ReviewPanel.h"

#include <QGridLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace odontary::ui
{

ReviewPanel::ReviewPanel(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("reviewPanel"));
    m_summary = new QLabel;
    m_summary->setWordWrap(true);
    m_summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_annotationStatus = new QLabel;
    m_annotationStatus->setWordWrap(true);

    m_comment = new QPlainTextEdit;
    m_comment->setPlaceholderText(tr("Comment (required for reject, adjudication, return and reopen)"));
    m_comment->setObjectName(QStringLiteral("reviewComment"));
    m_comment->setMaximumHeight(60);
    m_history = new QPlainTextEdit;
    m_history->setObjectName(QStringLiteral("reviewHistory"));
    m_history->setReadOnly(true);
    m_history->setPlaceholderText(tr("Review history of the selected annotation"));

    auto button = [this](const QString& text, const QString& name) {
        auto* b = new QPushButton(text);
        b->setObjectName(name);
        return b;
    };
    m_assign = button(tr("Assign…"), QStringLiteral("assignButton"));
    m_submit = button(tr("Submit for review"), QStringLiteral("submitButton"));
    m_accept = button(tr("Accept"), QStringLiteral("acceptButton"));
    m_reject = button(tr("Reject"), QStringLiteral("rejectButton"));
    m_uphold = button(tr("Adjudicate: keep"), QStringLiteral("upholdButton"));
    m_overturn = button(tr("Adjudicate: exclude"), QStringLiteral("overturnButton"));
    m_return = button(tr("Return to annotator"), QStringLiteral("returnButton"));
    m_approve = button(tr("Approve image"), QStringLiteral("approveButton"));
    m_reopen = button(tr("Reopen approved image"), QStringLiteral("reopenButton"));

    auto* grid = new QGridLayout;
    grid->addWidget(m_assign, 0, 0);
    grid->addWidget(m_submit, 0, 1);
    grid->addWidget(m_accept, 1, 0);
    grid->addWidget(m_reject, 1, 1);
    grid->addWidget(m_uphold, 2, 0);
    grid->addWidget(m_overturn, 2, 1);
    grid->addWidget(m_return, 3, 0);
    grid->addWidget(m_approve, 3, 1);
    grid->addWidget(m_reopen, 4, 0, 1, 2);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_summary);
    layout->addWidget(m_annotationStatus);
    layout->addWidget(m_comment);
    layout->addLayout(grid);
    layout->addWidget(m_history, 1);

    connect(m_assign, &QPushButton::clicked, this, [this]() { emit assignRequested(); });
    connect(m_submit, &QPushButton::clicked, this, [this]() { emit submitRequested(); });
    connect(m_accept, &QPushButton::clicked, this, [this]() { emit acceptRequested(commentText()); });
    connect(m_reject, &QPushButton::clicked, this, [this]() { emit rejectRequested(commentText()); });
    connect(m_uphold, &QPushButton::clicked, this, [this]() { emit adjudicateRequested(true, commentText()); });
    connect(m_overturn, &QPushButton::clicked, this, [this]() { emit adjudicateRequested(false, commentText()); });
    connect(m_return, &QPushButton::clicked, this, [this]() { emit returnRequested(commentText()); });
    connect(m_approve, &QPushButton::clicked, this, [this]() { emit approveRequested(); });
    connect(m_reopen, &QPushButton::clicked, this, [this]() { emit reopenRequested(commentText()); });
    clear();
}

QString ReviewPanel::commentText() const
{
    return m_comment->toPlainText().trimmed();
}

void ReviewPanel::clearComment()
{
    m_comment->clear();
}

void ReviewPanel::clear()
{
    setState(tr("No image selected."), app::ImageActions{}, false, QString(), false, QString());
}

void ReviewPanel::setState(const QString& imageSummary, const app::ImageActions& actions, bool annotationSelected,
                           const QString& annotationStatus, bool annotationDisputed, const QString& history)
{
    m_summary->setText(imageSummary);
    m_annotationStatus->setText(annotationSelected ? tr("Selected annotation: %1").arg(annotationStatus)
                                                   : tr("Select an annotation to review it."));
    m_history->setPlainText(history);
    m_assign->setEnabled(actions.canAssign);
    m_submit->setEnabled(actions.canSubmit);
    m_accept->setEnabled(actions.canReview && annotationSelected);
    m_reject->setEnabled(actions.canReview && annotationSelected);
    m_uphold->setEnabled(actions.canAdjudicate && annotationSelected && annotationDisputed);
    m_overturn->setEnabled(actions.canAdjudicate && annotationSelected && annotationDisputed);
    m_return->setEnabled(actions.canReturn);
    m_approve->setEnabled(actions.canApprove);
    m_approve->setToolTip(actions.approvalBlockers.isEmpty()
                              ? QString()
                              : tr("Cannot approve yet:\n• %1").arg(actions.approvalBlockers.join(QStringLiteral("\n• "))));
    m_reopen->setEnabled(actions.canReopen);
    m_submit->setToolTip(actions.editMode == app::EditMode::Annotate && !actions.canSubmit
                             ? tr("Add at least one annotation first (record absent findings explicitly).")
                             : QString());
}

} // namespace odontary::ui
