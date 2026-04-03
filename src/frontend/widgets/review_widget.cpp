// src/frontend/widgets/review_widget.cpp
#include "review_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
ReviewWidget::ReviewWidget(QWidget* p) : QWidget(p) { setupUI(); }
void ReviewWidget::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("REVIEW", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void ReviewWidget::refresh(const QVector<Shot>&) {}
void ReviewWidget::loadShot(const Shot&) {}
} // namespace BB
