// src/frontend/widgets/stats_bar_widget.h
#pragma once
#include <QWidget>
#include <QLabel>
#include <QVector>
#include "../../shared/models/shot_model.h"
namespace BB {
class StatsBarWidget : public QWidget {
    Q_OBJECT
public:
    explicit StatsBarWidget(QWidget* parent=nullptr);
    void refresh(const QVector<Shot>& shots);
    void loadShot(const Shot& s);
signals:
    void shotSelected(const Shot& s);
private:
    void setupUI();
};
} // namespace BB
