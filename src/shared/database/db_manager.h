// =============================================================================
// BLACKBOY Studio OS — Database Manager
// File: src/shared/database/db_manager.h
// =============================================================================
#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>
#include <functional>
#include "../models/shot_model.h"
#include "../models/project_model.h"

#ifdef BB_HAS_MONGO
#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/pool.hpp>
#include <bsoncxx/builder/stream/document.hpp>
#include <bsoncxx/json.hpp>
#endif

namespace BB {

class DbManager : public QObject {
    Q_OBJECT

public:
    explicit DbManager(QObject* parent = nullptr);
    ~DbManager();

    // ── Connection ───────────────────────────────────────────────────────────
    bool connect(const QString& uri = "mongodb://localhost:27017",
                 const QString& database = "bb_studio_os");
    void disconnect();
    bool isConnected() const;

    // ── Shots CRUD ───────────────────────────────────────────────────────────
    QVector<Shot>  getAllShots(const QString& projectId);
    Shot           getShotById(const QString& id);
    bool           insertShot(const Shot& shot);
    bool           updateShot(const Shot& shot);
    bool           deleteShot(const QString& id);

    // ── Projects CRUD ────────────────────────────────────────────────────────
    QVector<Project> getAllProjects();
    Project          getProjectById(const QString& id);
    bool             insertProject(const Project& project);
    bool             updateProject(const Project& project);

    // ── Sequences ────────────────────────────────────────────────────────────
    QVector<Sequence> getSequencesByProject(const QString& projectId);

    // ── Artists ──────────────────────────────────────────────────────────────
    QVector<Artist> getAllArtists();

    // ── Notifications ────────────────────────────────────────────────────────
    void emitShotCreated(const Shot& s);
    void emitBidUpdated(const Shot& s);
    void emitOverAllocation(const Shot& s);

    // ── Mode ─────────────────────────────────────────────────────────────────
    enum class Mode { MongoDB, SQLite };
    Mode currentMode() const;

signals:
    void connected();
    void disconnected();
    void errorOccurred(const QString& msg);
    void shotCreated(const Shot& shot);
    void bidUpdated(const Shot& shot);
    void overAllocationDetected(const Shot& shot, double amount);
    void artistAssigned(const QString& shotId, const QString& artistId);

private:
    // ── SQLite fallback ──────────────────────────────────────────────────────
    bool  initSQLite();
    bool  execSQL(const QString& sql);
    QVector<Shot> queryShotsSQL(const QString& whereClause = "");

    // ── MongoDB helpers ──────────────────────────────────────────────────────
#ifdef BB_HAS_MONGO
    mongocxx::instance m_mongoInstance;
    std::unique_ptr<mongocxx::pool> m_pool;

    mongocxx::collection getCollection(const QString& name);
    Shot    bsonToShot(const bsoncxx::document::view& doc);
    bsoncxx::document::value shotToBson(const Shot& shot);
#endif

    bool    m_connected  = false;
    Mode    m_mode       = Mode::SQLite;
    QString m_database;
    QString m_sqlitePath;
};

} // namespace BB
