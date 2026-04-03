// src/frontend/models/artist_table_model.cpp
#include "artist_table_model.h"
namespace BB {
ArtistTableModel::ArtistTableModel(QObject* p) : QAbstractTableModel(p) {}
QVariant ArtistTableModel::data(const QModelIndex& idx, int role) const {
    if (!idx.isValid() || role!=Qt::DisplayRole) return {};
    const Artist& a = m_artists[idx.row()];
    switch(idx.column()){
    case 0: return a.name;
    case 1: return a.role;
    case 2: return a.email;
    case 3: return a.active ? "Active" : "Inactive";
    }
    return {};
}
QVariant ArtistTableModel::headerData(int s, Qt::Orientation o, int role) const {
    if (o==Qt::Horizontal && role==Qt::DisplayRole) {
        static QStringList h={"NAME","ROLE","EMAIL","STATUS"};
        if (s<h.size()) return h[s];
    }
    return {};
}
} // namespace BB
