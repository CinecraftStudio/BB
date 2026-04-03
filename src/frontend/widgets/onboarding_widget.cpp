// src/frontend/widgets/onboarding_widget.cpp
#include "onboarding_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
namespace BB {
OnboardingWidget::OnboardingWidget(QWidget* p) : QWidget(p) { setupUI(); }
void OnboardingWidget::setupUI() {
    auto* l = new QHBoxLayout(this);
    l->setContentsMargins(12,8,12,8);
    auto* lbl = new QLabel("ONBOARDING", this);
    lbl->setObjectName("panelTitle");
    l->addWidget(lbl);
}
void OnboardingWidget::refresh(const QVector<Shot>&) {}
void OnboardingWidget::loadShot(const Shot&) {}
} // namespace BB
