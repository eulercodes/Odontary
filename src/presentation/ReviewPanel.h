#pragma once

#include "application/ReviewService.h"

#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace odontary::ui
{

class ReviewPanel : public QWidget
{
    Q_OBJECT
  public:
    explicit ReviewPanel(QWidget* parent = nullptr);

    void setState(const QString& imageSummary, const app::ImageActions& actions, bool annotationSelected,
                  const QString& annotationStatus, bool annotationDisputed, const QString& history);
    void clear();
    QString commentText() const;
    void clearComment();

  signals:
    void assignRequested();
    void submitRequested();
    void acceptRequested(const QString& comment);
    void rejectRequested(const QString& comment);
    void adjudicateRequested(bool upholdAnnotation, const QString& comment);
    void returnRequested(const QString& comment);
    void approveRequested();
    void reopenRequested(const QString& comment);

  private:
    QLabel* m_summary;
    QLabel* m_annotationStatus;
    QPlainTextEdit* m_comment;
    QPlainTextEdit* m_history;
    QPushButton* m_assign;
    QPushButton* m_submit;
    QPushButton* m_accept;
    QPushButton* m_reject;
    QPushButton* m_uphold;
    QPushButton* m_overturn;
    QPushButton* m_return;
    QPushButton* m_approve;
    QPushButton* m_reopen;
};

} // namespace odontary::ui
