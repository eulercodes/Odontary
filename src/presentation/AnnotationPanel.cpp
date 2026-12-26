#include "presentation/AnnotationPanel.h"

#include "domain/Tooth.h"
#include "presentation/AnnotationBoxItem.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

namespace odontary::ui
{

using namespace odontary::domain;

namespace
{

enum Column { ColId, ColCategory, ColTooth, ColStatus, ColConfidence, ColReview, ColRevision, ColCount };

QString categoryText(DiseaseCategory c)
{
    switch (c) {
    case DiseaseCategory::Caries:
        return QObject::tr("Caries");
    case DiseaseCategory::ImpactedTooth:
        return QObject::tr("Impacted tooth");
    case DiseaseCategory::PeriapicalLesion:
        return QObject::tr("Periapical lesion");
    }
    return {};
}

QString statusText(FindingStatus s)
{
    switch (s) {
    case FindingStatus::Present:
        return QObject::tr("Present");
    case FindingStatus::Absent:
        return QObject::tr("Absent");
    case FindingStatus::Uncertain:
        return QObject::tr("Uncertain");
    }
    return {};
}

QString confidenceText(Confidence c)
{
    switch (c) {
    case Confidence::Unspecified:
        return QObject::tr("Unspecified");
    case Confidence::Low:
        return QObject::tr("Low");
    case Confidence::Medium:
        return QObject::tr("Medium");
    case Confidence::High:
        return QObject::tr("High");
    }
    return {};
}

QComboBox* categoryCombo()
{
    auto* c = new QComboBox;
    for (auto v : {DiseaseCategory::Caries, DiseaseCategory::ImpactedTooth, DiseaseCategory::PeriapicalLesion})
        c->addItem(categoryText(v), static_cast<int>(v));
    return c;
}

} // namespace

AnnotationPanel::AnnotationPanel(QWidget* parent) : QWidget(parent), m_model(new QStandardItemModel(0, ColCount, this))
{
    setObjectName(QStringLiteral("annotationPanel"));
    m_model->setHorizontalHeaderLabels(
        {tr("ID"), tr("Category"), tr("Tooth"), tr("Status"), tr("Confidence"), tr("Review"), tr("Rev")});

    m_drawCategory = categoryCombo();
    m_drawCategory->setObjectName(QStringLiteral("drawCategory"));
    m_markAbsent = new QPushButton(tr("Mark absent"));
    m_markUncertain = new QPushButton(tr("Mark uncertain"));
    m_markAbsent->setToolTip(
        tr("Record that the selected category is absent (for the selected tooth, if any). No region is stored."));
    m_markUncertain->setToolTip(tr("Record that the selected category is uncertain or not assessable, without a region."));
    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("New findings:")));
    top->addWidget(m_drawCategory, 1);
    auto* top2 = new QHBoxLayout;
    top2->addWidget(m_markAbsent);
    top2->addWidget(m_markUncertain);

    m_table = new QTableView;
    m_table->setObjectName(QStringLiteral("annotationTable"));
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setMinimumHeight(150);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);

    m_category = categoryCombo();
    m_status = new QComboBox;
    for (auto v : {FindingStatus::Present, FindingStatus::Uncertain, FindingStatus::Absent})
        m_status->addItem(statusText(v), static_cast<int>(v));
    m_tooth = new QComboBox;
    m_tooth->addItem(tr("— none —"), 0);
    for (int fdi : fdi::permanentTeeth())
        m_tooth->addItem(fdi::displayName(fdi), fdi);
    m_confidence = new QComboBox;
    for (auto v : {Confidence::Unspecified, Confidence::Low, Confidence::Medium, Confidence::High})
        m_confidence->addItem(confidenceText(v), static_cast<int>(v));
    m_notes = new QPlainTextEdit;
    m_notes->setMaximumHeight(56);
    m_info = new QLabel;
    m_info->setWordWrap(true);
    m_apply = new QPushButton(tr("Apply changes"));
    m_delete = new QPushButton(tr("Delete"));

    auto* form = new QFormLayout;
    form->addRow(tr("Category"), m_category);
    form->addRow(tr("Status"), m_status);
    form->addRow(tr("Tooth (FDI)"), m_tooth);
    form->addRow(tr("Confidence"), m_confidence);
    form->addRow(tr("Notes"), m_notes);
    auto* formButtons = new QHBoxLayout;
    formButtons->addWidget(m_apply);
    formButtons->addWidget(m_delete);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addLayout(top2);
    layout->addWidget(m_table, 1);
    layout->addLayout(form);
    layout->addWidget(m_info);
    layout->addLayout(formButtons);

    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this]() {
        loadForm();
        if (!m_loading)
            emit annotationSelected(selectedId());
    });
    connect(m_apply, &QPushButton::clicked, this, [this]() { onApply(); });
    connect(m_delete, &QPushButton::clicked, this, [this]() {
        if (selectedId() != 0)
            emit deleteRequested(selectedId());
    });
    connect(m_markAbsent, &QPushButton::clicked, this, [this]() { emit addWithoutRegionRequested(FindingStatus::Absent); });
    connect(m_markUncertain, &QPushButton::clicked, this, [this]() { emit addWithoutRegionRequested(FindingStatus::Uncertain); });
    loadForm();
}

void AnnotationPanel::setEnabledForImage(bool enabled)
{
    m_imageOpen = enabled;
    m_drawCategory->setEnabled(enabled && m_canCreate);
    m_markAbsent->setEnabled(enabled && m_canCreate);
    m_markUncertain->setEnabled(enabled && m_canCreate);
    m_table->setEnabled(enabled);
    loadForm();
}

void AnnotationPanel::setPermissions(bool canCreate, bool canEdit)
{
    m_canCreate = canCreate;
    m_canEdit = canEdit;
    setEnabledForImage(m_imageOpen);
}

DiseaseCategory AnnotationPanel::drawCategory() const
{
    return static_cast<DiseaseCategory>(m_drawCategory->currentData().toInt());
}

void AnnotationPanel::setAnnotations(const QVector<Annotation>& annotations,
                                     const QMap<qint64, AnnotationReviewStatus>& reviewStatuses)
{
    const qint64 keep = selectedId();
    m_loading = true;
    m_annotations = annotations;
    m_model->removeRows(0, m_model->rowCount());
    for (const Annotation& a : annotations) {
        auto* id = new QStandardItem;
        id->setData(a.id, Qt::EditRole);
        auto* cat = new QStandardItem(categoryText(a.category));
        cat->setData(categoryColor(a.category), Qt::DecorationRole);
        auto* tooth = new QStandardItem(a.toothFdi ? QString::number(*a.toothFdi) : QStringLiteral("—"));
        auto* status = new QStandardItem(statusText(a.status) + (a.geometry ? QString() : tr(" (no region)")));
        auto* conf = new QStandardItem(confidenceText(a.confidence));
        auto* rev = new QStandardItem;
        rev->setData(a.revision, Qt::EditRole);
        auto* review = new QStandardItem(reviewStatuses.contains(a.id) ? displayName(reviewStatuses.value(a.id)) : QString());
        m_model->appendRow({id, cat, tooth, status, conf, review, rev});
    }
    m_table->resizeColumnsToContents();
    m_loading = false;
    selectAnnotation(keep);
    loadForm();
}

void AnnotationPanel::selectAnnotation(qint64 id)
{
    const bool wasLoading = m_loading;
    m_loading = true;
    m_table->clearSelection();
    m_table->setCurrentIndex(QModelIndex());
    if (id != 0) {
        for (int row = 0; row < m_model->rowCount(); ++row) {
            if (m_model->item(row, ColId)->data(Qt::EditRole).toLongLong() == id) {
                m_table->selectRow(row);
                m_table->setCurrentIndex(m_model->index(row, 0));
                break;
            }
        }
    }
    m_loading = wasLoading;
    loadForm();
}

qint64 AnnotationPanel::selectedId() const
{
    const QModelIndex idx = m_table->currentIndex();
    return idx.isValid() ? m_model->item(idx.row(), ColId)->data(Qt::EditRole).toLongLong() : 0;
}

std::optional<Annotation> AnnotationPanel::selectedAnnotation() const
{
    const qint64 id = selectedId();
    for (const Annotation& a : m_annotations)
        if (a.id == id)
            return a;
    return std::nullopt;
}

void AnnotationPanel::loadForm()
{
    const auto a = selectedAnnotation();
    const bool has = a.has_value();
    for (QWidget* w : {static_cast<QWidget*>(m_category), static_cast<QWidget*>(m_status), static_cast<QWidget*>(m_tooth),
                       static_cast<QWidget*>(m_confidence), static_cast<QWidget*>(m_notes), static_cast<QWidget*>(m_apply)})
        w->setEnabled(has && m_canEdit);
    m_delete->setEnabled(has && m_canCreate);
    if (!has) {
        m_info->setText(tr("No annotation selected."));
        m_notes->clear();
        return;
    }
    m_category->setCurrentIndex(m_category->findData(static_cast<int>(a->category)));
    m_status->setCurrentIndex(m_status->findData(static_cast<int>(a->status)));
    m_tooth->setCurrentIndex(m_tooth->findData(a->toothFdi.value_or(0)));
    m_confidence->setCurrentIndex(m_confidence->findData(static_cast<int>(a->confidence)));
    m_notes->setPlainText(a->notes);
    m_info->setText(tr("Revision %1 · annotator %2 · modified %3 UTC")
                        .arg(a->revision)
                        .arg(a->annotator, a->modifiedAt.left(19).replace(QLatin1Char('T'), QLatin1Char(' '))));
}

void AnnotationPanel::onApply()
{
    auto a = selectedAnnotation();
    if (!a)
        return;
    a->category = static_cast<DiseaseCategory>(m_category->currentData().toInt());
    a->status = static_cast<FindingStatus>(m_status->currentData().toInt());
    const int tooth = m_tooth->currentData().toInt();
    a->toothFdi = tooth == 0 ? std::nullopt : std::optional<int>(tooth);
    a->quadrant = std::nullopt;
    a->confidence = static_cast<Confidence>(m_confidence->currentData().toInt());
    a->notes = m_notes->toPlainText();
    emit applyRequested(*a);
}

} // namespace odontary::ui
