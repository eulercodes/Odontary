#pragma once

#include "domain/Annotation.h"

#include <QVector>
#include <QWidget>

#include <optional>

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QStandardItemModel;
class QTableView;

namespace odontary::ui
{

class AnnotationPanel : public QWidget
{
    Q_OBJECT
  public:
    explicit AnnotationPanel(QWidget* parent = nullptr);

    void setAnnotations(const QVector<domain::Annotation>& annotations);
    void selectAnnotation(qint64 id);
    qint64 selectedId() const;
    std::optional<domain::Annotation> selectedAnnotation() const;
    domain::DiseaseCategory drawCategory() const;
    void setEnabledForImage(bool enabled);

  signals:
    void annotationSelected(qint64 id);
    void applyRequested(const odontary::domain::Annotation& edited);
    void deleteRequested(qint64 id);
    void addWithoutRegionRequested(odontary::domain::FindingStatus status);

  private:
    void loadForm();
    void onApply();

    QVector<domain::Annotation> m_annotations;
    QStandardItemModel* m_model;
    QTableView* m_table;
    QComboBox* m_drawCategory;
    QComboBox* m_category;
    QComboBox* m_status;
    QComboBox* m_tooth;
    QComboBox* m_confidence;
    QPlainTextEdit* m_notes;
    QLabel* m_info;
    QPushButton* m_apply;
    QPushButton* m_delete;
    QPushButton* m_markAbsent;
    QPushButton* m_markUncertain;
    bool m_loading = false;
};

} // namespace odontary::ui
