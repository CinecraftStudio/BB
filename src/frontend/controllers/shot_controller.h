// src/frontend/controllers/shot_controller.h
#pragma once
#include <QObject>
#include "../../shared/database/db_manager.h"
namespace BB {
class ShotController : public QObject {
    Q_OBJECT
public:
    explicit ShotController(DbManager* db, QObject* parent=nullptr);
    void exportReport(const QString& path, const QString& projectId);
signals:
    void reportExported(const QString& path);
private:
    DbManager* m_db;
};
} // namespace BB
