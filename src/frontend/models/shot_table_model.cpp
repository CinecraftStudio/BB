// src/frontend/models/shot_table_model.cpp
#include "shot_table_model.h"
#include <QColor>
namespace BB {
const QStringList ShotTableModel::HEADERS = {"CODE","SEQUENCE","STATUS","BID $K","ASSIGNED","REMAINING","UTIL%"};
ShotTableModel::ShotTableModel(QObject* p) : QAbstractTableModel(p) {}
int ShotTableModel::rowCount(const QModelIndex&) const { return m_shots.size(); }
int ShotTableModel::columnCount(const QModelIndex&) const { return HEADERS.size(); }
QVariant ShotTableModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || idx.row() >= m_shots.size()) return {};
    const Shot& s = m_shots[idx.row()];
    if (role == Qt::DisplayRole) {
        switch(idx.column()) {
        case 0: return s.code;
        case 1: return s.sequenceId;
        case 2: return Shot::statusToString(s.status);
        case 3: return QString("$%1K").arg(s.bid,0,'f',2);
        case 4: return QString("$%1K").arg(s.assignedTotal(),0,'f',2);
        case 5: return QString("$%1K").arg(s.remaining(),0,'f',2);
        case 6: return QString("%1%").arg(s.utilisation()*100.0,0,'f',1);
        }
    }
    if (role == Qt::ForegroundRole) {
        if (idx.column()==5 && s.isOverAllocated()) return QColor("#ef4444");
        if (idx.column()==6) {
            double u = s.utilisation();
            if (u>1.0) return QColor("#ef4444");
            if (u>0.85) return QColor("#eab308");
            return QColor("#22c55e");
        }
    }
    if (role == Qt::UserRole+1 && idx.column()==0) return s.heatScore;
    return {};
}
QVariant ShotTableModel::headerData(int s, Qt::Orientation o, int role) const {
    if (o==Qt::Horizontal && role==Qt::DisplayRole && s<HEADERS.size()) return HEADERS[s];
    return {};
}
void ShotTableModel::setShots(const QVector<Shot>& shots) {
    beginResetModel(); m_shots=shots; endResetModel();
}
void ShotTableModel::addShot(const Shot& s) {
    beginInsertRows({},m_shots.size(),m_shots.size()); m_shots.append(s); endInsertRows();
}
void ShotTableModel::updateShot(const Shot& s) {
    for (int i=0;i<m_shots.size();++i) {
        if (m_shots[i].id==s.id) {
            m_shots[i]=s; emit dataChanged(index(i,0),index(i,columnCount()-1)); return;
        }
    }
}
} // namespace BB
