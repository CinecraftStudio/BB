// src/frontend/controllers/shot_controller.cpp
#include "shot_controller.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
namespace BB {
ShotController::ShotController(DbManager* db, QObject* p) : QObject(p), m_db(db) {}
void ShotController::exportReport(const QString& path, const QString& pid) {
    auto shots = m_db->getAllShots(pid);
    QJsonArray arr;
    for (const auto& s : shots) arr.append(s.toJson());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        emit reportExported(path);
    }
}
} // namespace BB
