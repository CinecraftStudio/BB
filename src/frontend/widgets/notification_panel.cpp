// src/frontend/widgets/notification_panel.cpp
#include "notification_panel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
NotificationPanel::NotificationPanel(QWidget* p) : QWidget(p) { setupUI(); }
void NotificationPanel::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("NOTIFICATION PANEL", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void NotificationPanel::refresh(const QVector<Shot>&) {}
void NotificationPanel::loadShot(const Shot&) {}
} // namespace BB
