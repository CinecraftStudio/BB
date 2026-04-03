// =============================================================================
// BLACKBOY Studio OS — Shot Table Widget
// File: src/frontend/widgets/shot_table_widget.h
// =============================================================================
#pragma once

#include <QWidget>
#include <QTableView>
#include <QHeaderView>
#include <QSortFilterProxyModel>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QVector>
#include "../../shared/models/shot_model.h"

namespace BB {

// ─── Custom item delegate for coloured cells ──────────────────────────────────
class ShotTableDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit ShotTableDelegate(QObject* parent = nullptr);
    void paint(QPainter* p, const QStyleOptionViewItem& opt,
               const QModelIndex& idx) const override;
    QSize sizeHint(const QStyleOptionViewItem& opt,
                   const QModelIndex& idx) const override;
};

// ─── ShotTableWidget ──────────────────────────────────────────────────────────
class ShotTableWidget : public QWidget {
    Q_OBJECT

public:
    explicit ShotTableWidget(QWidget* parent = nullptr);

    void loadShots(const QVector<Shot>& shots);
    void addShot(const Shot& shot);
    void refreshShot(const Shot& shot);
    void selectAll();
    void clearSelection();

signals:
    void shotSelected(const Shot& shot);
    void shotDoubleClicked(const Shot& shot);
    void selectionCleared();

private slots:
    void onSelectionChanged(const QModelIndex& cur, const QModelIndex& prev);
    void onDoubleClicked(const QModelIndex& idx);
    void onFilterChanged(const QString& text);
    void onStatusFilterChanged(int idx);
    void onColumnResized();

private:
    void setupUI();
    void setupHeader();
    void applyColumnWidths();
    Shot shotAtRow(int row) const;
    QColor heatColor(double score) const;
    QColor statusColor(ShotStatus s) const;

    QTableView*              m_table       = nullptr;
    QSortFilterProxyModel*   m_proxy       = nullptr;
    class ShotTableModel*    m_model       = nullptr;
    ShotTableDelegate*       m_delegate    = nullptr;

    QLineEdit*  m_searchBox     = nullptr;
    QComboBox*  m_statusFilter  = nullptr;
    QLabel*     m_countLabel    = nullptr;

    QVector<Shot> m_shots;
    int           m_selectedRow = -1;
};

} // namespace BB
