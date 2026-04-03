// src/frontend/widgets/shot_table_widget.cpp
#include "shot_table_widget.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QJsonArray>
#include <QDebug>

namespace BB {

// ═══════════════════════════════════════════════════════════════════════════
// Shot Table Widget Implementation
// ═══════════════════════════════════════════════════════════════════════════

#include "../models/shot_table_model.h"

// ── ShotTableDelegate ─────────────────────────────────────────────────────────
ShotTableDelegate::ShotTableDelegate(QObject* p) : QStyledItemDelegate(p) {}

void ShotTableDelegate::paint(QPainter* p, const QStyleOptionViewItem& opt,
                               const QModelIndex& idx) const {
    QStyledItemDelegate::paint(p, opt, idx);
    // Draw heat dot in column 0
    if (idx.column() == 0) {
        double heat = idx.data(Qt::UserRole+1).toDouble();
        int lv = (heat < 0.9) ? 0 : (heat < 1.3) ? 1 : 2;
        QColor c = lv==0 ? QColor("#22c55e") : lv==1 ? QColor("#eab308") : QColor("#ef4444");
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setBrush(c); p->setPen(Qt::NoPen);
        QRect r(opt.rect.right()-14, opt.rect.center().y()-3, 7, 7);
        p->drawEllipse(r);
        p->restore();
    }
}

QSize ShotTableDelegate::sizeHint(const QStyleOptionViewItem& opt,
                                    const QModelIndex& idx) const {
    Q_UNUSED(idx) Q_UNUSED(opt) return {0, 36};
}

// ── ShotTableWidget ───────────────────────────────────────────────────────────
ShotTableWidget::ShotTableWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void ShotTableWidget::setupUI() {
    QVBoxLayout* l = new QVBoxLayout(this);
    l->setSpacing(0); l->setContentsMargins(0,0,0,0);

    // Header
    QWidget* hdr = new QWidget; hdr->setObjectName("panelHeader");
    QHBoxLayout* hl = new QHBoxLayout(hdr);
    hl->setContentsMargins(12,8,12,8);
    QLabel* title = new QLabel("SHOT GRID"); title->setObjectName("panelTitle");
    m_searchBox = new QLineEdit; m_searchBox->setPlaceholderText("Search shots...");
    m_searchBox->setFixedWidth(180);
    m_statusFilter = new QComboBox;
    m_statusFilter->addItems({"All","WIP","REV","DONE","HOLD"});
    m_countLabel = new QLabel("0 shots"); m_countLabel->setObjectName("countLabel");
    hl->addWidget(title); hl->addStretch();
    hl->addWidget(m_searchBox); hl->addWidget(m_statusFilter); hl->addWidget(m_countLabel);
    l->addWidget(hdr);

    // Table
    m_model    = new ShotTableModel(this);
    m_proxy    = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);

    m_table    = new QTableView(this);
    m_delegate = new ShotTableDelegate(this);
    m_table->setModel(m_proxy);
    m_table->setItemDelegate(m_delegate);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setSortingEnabled(true);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    l->addWidget(m_table, 1);

    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, &ShotTableWidget::onSelectionChanged);
    connect(m_table, &QTableView::doubleClicked, this, &ShotTableWidget::onDoubleClicked);
    connect(m_searchBox, &QLineEdit::textChanged, this, &ShotTableWidget::onFilterChanged);
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ShotTableWidget::onStatusFilterChanged);
}

void ShotTableWidget::loadShots(const QVector<Shot>& shots) {
    m_shots = shots;
    m_model->setShots(shots);
    m_countLabel->setText(QString("%1 shots").arg(shots.size()));
}

void ShotTableWidget::addShot(const Shot& shot) {
    m_shots.append(shot);
    m_model->addShot(shot);
    m_countLabel->setText(QString("%1 shots").arg(m_shots.size()));
}

void ShotTableWidget::refreshShot(const Shot& shot) {
    for (auto& s : m_shots)
        if (s.id == shot.id) { s = shot; break; }
    m_model->updateShot(shot);
}

void ShotTableWidget::selectAll()    { m_table->selectAll(); }
void ShotTableWidget::clearSelection(){ m_table->clearSelection(); }

void ShotTableWidget::onSelectionChanged(const QModelIndex& cur, const QModelIndex&) {
    if (!cur.isValid()) return;
    QModelIndex src = m_proxy->mapToSource(cur);
    int row = src.row();
    if (row >= 0 && row < m_shots.size())
        emit shotSelected(m_shots[row]);
}

void ShotTableWidget::onDoubleClicked(const QModelIndex& idx) {
    QModelIndex src = m_proxy->mapToSource(idx);
    int row = src.row();
    if (row >= 0 && row < m_shots.size())
        emit shotDoubleClicked(m_shots[row]);
}

void ShotTableWidget::onFilterChanged(const QString& text) {
    m_proxy->setFilterFixedString(text);
}

void ShotTableWidget::onStatusFilterChanged(int i) {
    if (i == 0) { m_proxy->setFilterRegularExpression(""); return; }
    const QStringList tags={"","WIP","REV","DONE","HOLD"};
    m_proxy->setFilterKeyColumn(2);
    m_proxy->setFilterFixedString(tags[i]);
}

} // namespace BB
