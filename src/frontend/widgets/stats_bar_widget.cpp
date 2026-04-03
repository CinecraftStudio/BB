// src/frontend/widgets/stats_bar_widget.cpp
#include "stats_bar_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
StatsBarWidget::StatsBarWidget(QWidget* p) : QWidget(p) { setupUI(); }
void StatsBarWidget::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("STATS BAR", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void StatsBarWidget::refresh(const QVector<Shot>&) {}
void StatsBarWidget::loadShot(const Shot&) {}
} // namespace BB
