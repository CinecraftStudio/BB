// src/frontend/widgets/artist_table_widget.cpp
#include "artist_table_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
ArtistTableWidget::ArtistTableWidget(QWidget* p) : QWidget(p) { setupUI(); }
void ArtistTableWidget::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("ARTIST TABLE", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void ArtistTableWidget::refresh(const QVector<Shot>&) {}
void ArtistTableWidget::loadShot(const Shot&) {}
} // namespace BB
