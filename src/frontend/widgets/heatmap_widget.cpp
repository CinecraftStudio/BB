// src/frontend/widgets/heatmap_widget.cpp
#include "heatmap_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
HeatmapWidget::HeatmapWidget(QWidget* p) : QWidget(p) { setupUI(); }
void HeatmapWidget::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("HEATMAP", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void HeatmapWidget::refresh(const QVector<Shot>&) {}
void HeatmapWidget::loadShot(const Shot&) {}
} // namespace BB
