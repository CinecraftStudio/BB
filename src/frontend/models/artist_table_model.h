// src/frontend/models/artist_table_model.h
#pragma once
#include <QAbstractTableModel>
#include "../../shared/models/project_model.h"
namespace BB {
class ArtistTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit ArtistTableModel(QObject* p=nullptr);
    int rowCount(const QModelIndex&) const override { return m_artists.size(); }
    int columnCount(const QModelIndex&) const override { return 4; }
    QVariant data(const QModelIndex& idx, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void setArtists(const QVector<Artist>& a) { beginResetModel(); m_artists=a; endResetModel(); }
private:
    QVector<Artist> m_artists;
};
} // namespace BB
