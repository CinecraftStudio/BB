// src/frontend/models/shot_table_model.h
#pragma once
#include <QAbstractTableModel>
#include <QVector>
#include "../../shared/models/shot_model.h"
namespace BB {
class ShotTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit ShotTableModel(QObject* p = nullptr);
    int rowCount(const QModelIndex&) const override;
    int columnCount(const QModelIndex&) const override;
    QVariant data(const QModelIndex& idx, int role) const override;
    QVariant headerData(int sec, Qt::Orientation o, int role) const override;
    void setShots(const QVector<Shot>& shots);
    void addShot(const Shot& s);
    void updateShot(const Shot& s);
private:
    QVector<Shot> m_shots;
    static const QStringList HEADERS;
};
} // namespace BB
