// =============================================================================
// BLACKBOY Studio OS — Database Manager Implementation
// File: src/shared/database/db_manager.cpp
// =============================================================================
#include "db_manager.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QDir>
#include <QUuid>
#include <QDebug>

#ifdef BB_HAS_MONGO
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
using bsoncxx::builder::basic::document;
using bsoncxx::builder::basic::kvp;
#endif

namespace BB {

// ─── Constructor / Destructor ─────────────────────────────────────────────────
DbManager::DbManager(QObject* parent) : QObject(parent) {
    // Default SQLite path
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_sqlitePath = dataDir + "/bb_studio_os.db";
}

DbManager::~DbManager() {
    disconnect();
}

// ─── connect ──────────────────────────────────────────────────────────────────
bool DbManager::connect(const QString& uri, const QString& database) {
    m_database = database;

#ifdef BB_HAS_MONGO
    try {
        mongocxx::uri mongoUri(uri.toStdString());
        mongocxx::pool::options opts;
        m_pool = std::make_unique<mongocxx::pool>(mongoUri, opts);

        // Test connection
        auto client = m_pool->acquire();
        client->list_database_names();

        m_connected = true;
        m_mode = Mode::MongoDB;
        qDebug() << "[DB] Connected to MongoDB:" << database;
        emit connected();
        return true;
    } catch (const std::exception& e) {
        qWarning() << "[DB] MongoDB failed:" << e.what() << "— falling back to SQLite";
    }
#endif

    // SQLite fallback
    bool ok = initSQLite();
    if (ok) {
        m_connected = true;
        m_mode = Mode::SQLite;
        qDebug() << "[DB] Connected to SQLite:" << m_sqlitePath;
        emit connected();
    } else {
        emit errorOccurred("Failed to initialise local database");
    }
    return ok;
}

void DbManager::disconnect() {
    m_connected = false;
    QSqlDatabase::removeDatabase("bb_conn");
    emit disconnected();
}

bool DbManager::isConnected() const { return m_connected; }
DbManager::Mode DbManager::currentMode() const { return m_mode; }

// ─── SQLite init ──────────────────────────────────────────────────────────────
bool DbManager::initSQLite() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "bb_conn");
    db.setDatabaseName(m_sqlitePath);
    if (!db.open()) {
        qWarning() << "[DB] SQLite open failed:" << db.lastError().text();
        return false;
    }

    // Enable WAL for concurrent access
    execSQL("PRAGMA journal_mode=WAL");
    execSQL("PRAGMA foreign_keys=ON");

    // ── Projects table ───────────────────────────────────────────────────────
    execSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS projects (
            id          TEXT PRIMARY KEY,
            name        TEXT NOT NULL,
            client      TEXT,
            status      TEXT DEFAULT 'ACTIVE',
            budget      REAL DEFAULT 0.0,
            created_at  TEXT,
            updated_at  TEXT
        )
    )SQL");

    // ── Sequences table ──────────────────────────────────────────────────────
    execSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS sequences (
            id          TEXT PRIMARY KEY,
            project_id  TEXT NOT NULL,
            code        TEXT NOT NULL,
            description TEXT,
            FOREIGN KEY(project_id) REFERENCES projects(id)
        )
    )SQL");

    // ── Shots table ──────────────────────────────────────────────────────────
    execSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS shots (
            id              TEXT PRIMARY KEY,
            code            TEXT NOT NULL,
            sequence_id     TEXT,
            project_id      TEXT,
            bid             REAL DEFAULT 0.0,
            assigned_bids   TEXT DEFAULT '[]',
            status          TEXT DEFAULT 'WIP',
            heat_score      REAL DEFAULT 0.0,
            description     TEXT,
            thumbnail_url   TEXT,
            review_url      TEXT,
            created_at      TEXT,
            updated_at      TEXT
        )
    )SQL");

    // ── Artists table ─────────────────────────────────────────────────────────
    execSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS artists (
            id          TEXT PRIMARY KEY,
            name        TEXT NOT NULL,
            email       TEXT,
            role        TEXT DEFAULT 'COMP',
            department  TEXT,
            active      INTEGER DEFAULT 1
        )
    )SQL");

    // ── Notifications table ───────────────────────────────────────────────────
    execSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS notifications (
            id          TEXT PRIMARY KEY,
            type        TEXT,
            shot_id     TEXT,
            message     TEXT,
            read        INTEGER DEFAULT 0,
            created_at  TEXT
        )
    )SQL");

    // Insert demo data if empty
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.exec("SELECT COUNT(*) FROM shots");
    if (q.next() && q.value(0).toInt() == 0) {
        insertDemoData();
    }

    return true;
}

bool DbManager::execSQL(const QString& sql) {
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    if (!q.exec(sql)) {
        qWarning() << "[DB] SQL error:" << q.lastError().text();
        return false;
    }
    return true;
}

// ─── Demo data ────────────────────────────────────────────────────────────────
void DbManager::insertDemoData() {
    // Insert demo project
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.exec(R"SQL(
        INSERT OR IGNORE INTO projects(id, name, client, status, budget, created_at, updated_at)
        VALUES('proj_001','PROJECT TITAN','ACME STUDIOS','ACTIVE',50.0,
               datetime('now'), datetime('now'))
    )SQL");

    // Insert demo sequences
    const QStringList seqs = {"SEQ_01","SEQ_02","SEQ_03","SEQ_04"};
    for (const auto& s : seqs) {
        QSqlQuery sq(QSqlDatabase::database("bb_conn"));
        sq.prepare("INSERT OR IGNORE INTO sequences(id,project_id,code) VALUES(?,?,?)");
        sq.addBindValue(s.toLower());
        sq.addBindValue("proj_001");
        sq.addBindValue(s);
        sq.exec();
    }

    // Insert demo shots
    struct DemoShot { QString code,seq; double bid; QString status; };
    const QVector<DemoShot> demos = {
        {"SH_001","SEQ_01",3.5,"WIP"},{"SH_002","SEQ_01",1.5,"DONE"},
        {"SH_003","SEQ_01",4.0,"REV"},{"SH_004","SEQ_02",1.2,"WIP"},
        {"SH_005","SEQ_02",2.8,"HOLD"},{"SH_006","SEQ_02",2.0,"WIP"},
        {"SH_007","SEQ_03",1.8,"REV"},{"SH_008","SEQ_03",3.2,"WIP"},
        {"SH_009","SEQ_03",0.8,"DONE"},{"SH_010","SEQ_04",2.5,"WIP"},
        {"SH_011","SEQ_04",1.6,"REV"},{"SH_012","SEQ_04",3.0,"DONE"}
    };

    for (const auto& d : demos) {
        QJsonArray bids = QJsonArray{
            QJsonObject{{"artist_id","a1"},{"artist_name","Arjun K."},
                        {"role","COMP"},{"bid",d.bid * 0.6},{"status","WIP"}},
            QJsonObject{{"artist_id","a2"},{"artist_name","Meera S."},
                        {"role","FX"},{"bid",d.bid * 0.35},{"status","WIP"}}
        };
        QString bidsJson = QJsonDocument(bids).toJson(QJsonDocument::Compact);

        QSqlQuery sq(QSqlDatabase::database("bb_conn"));
        sq.prepare(R"SQL(
            INSERT OR IGNORE INTO shots
            (id,code,sequence_id,project_id,bid,assigned_bids,status,
             heat_score,created_at,updated_at)
            VALUES(?,?,?,?,?,?,?,?,datetime('now'),datetime('now'))
        )SQL");
        sq.addBindValue(d.code.toLower().replace("_","") + "_id");
        sq.addBindValue(d.code);
        sq.addBindValue(d.seq.toLower());
        sq.addBindValue("proj_001");
        sq.addBindValue(d.bid);
        sq.addBindValue(bidsJson);
        sq.addBindValue(d.status);
        sq.addBindValue(d.bid / 2.2);  // rough heat score
        sq.exec();
    }
}

// ─── getAllShots ──────────────────────────────────────────────────────────────
QVector<Shot> DbManager::getAllShots(const QString& projectId) {
    if (!m_connected) return {};

#ifdef BB_HAS_MONGO
    if (m_mode == Mode::MongoDB) {
        QVector<Shot> results;
        auto client = m_pool->acquire();
        auto coll   = (*client)[m_database.toStdString()]["shots"];

        bsoncxx::builder::basic::document filter;
        if (!projectId.isEmpty())
            filter.append(kvp("project_id", projectId.toStdString()));

        auto cursor = coll.find(filter.view());
        for (auto&& doc : cursor)
            results.append(bsonToShot(doc));
        return results;
    }
#endif

    return queryShotsSQL(projectId.isEmpty() ? "" :
                         "WHERE project_id = '" + projectId + "'");
}

// ─── queryShotsSQL ────────────────────────────────────────────────────────────
QVector<Shot> DbManager::queryShotsSQL(const QString& whereClause) {
    QVector<Shot> results;
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.exec("SELECT * FROM shots " + whereClause + " ORDER BY code ASC");

    while (q.next()) {
        Shot s;
        s.id          = q.value("id").toString();
        s.code        = q.value("code").toString();
        s.sequenceId  = q.value("sequence_id").toString();
        s.projectId   = q.value("project_id").toString();
        s.bid         = q.value("bid").toDouble();
        s.status      = Shot::statusFromString(q.value("status").toString());
        s.heatScore   = q.value("heat_score").toDouble();
        s.description = q.value("description").toString();
        s.thumbnailUrl= q.value("thumbnail_url").toString();
        s.reviewUrl   = q.value("review_url").toString();
        s.createdAt   = QDateTime::fromString(q.value("created_at").toString(),
                                               Qt::ISODate);
        s.updatedAt   = QDateTime::fromString(q.value("updated_at").toString(),
                                               Qt::ISODate);

        // Parse assigned_bids JSON
        QString bidsJson = q.value("assigned_bids").toString();
        QJsonDocument doc = QJsonDocument::fromJson(bidsJson.toUtf8());
        if (doc.isArray()) {
            for (const auto& v : doc.array())
                s.assignedBids.append(ArtistBid::fromJson(v.toObject()));
        }
        results.append(s);
    }
    return results;
}

// ─── updateShot ───────────────────────────────────────────────────────────────
bool DbManager::updateShot(const Shot& shot) {
    if (!m_connected) return false;

#ifdef BB_HAS_MONGO
    if (m_mode == Mode::MongoDB) {
        auto client = m_pool->acquire();
        auto coll   = (*client)[m_database.toStdString()]["shots"];
        auto filter = bsoncxx::builder::basic::make_document(
                          kvp("_id", shot.id.toStdString()));
        auto update = bsoncxx::builder::basic::make_document(
                          kvp("$set", shotToBson(shot)));
        coll.update_one(filter.view(), update.view());
        emit bidUpdated(shot);
        return true;
    }
#endif

    QJsonArray bids;
    for (const auto& ab : shot.assignedBids) bids.append(ab.toJson());
    QString bidsJson = QJsonDocument(bids).toJson(QJsonDocument::Compact);

    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare(R"SQL(
        UPDATE shots SET
            bid=?, assigned_bids=?, status=?, heat_score=?,
            description=?, thumbnail_url=?, review_url=?,
            updated_at=datetime('now')
        WHERE id=?
    )SQL");
    q.addBindValue(shot.bid);
    q.addBindValue(bidsJson);
    q.addBindValue(Shot::statusToString(shot.status));
    q.addBindValue(shot.heatScore);
    q.addBindValue(shot.description);
    q.addBindValue(shot.thumbnailUrl);
    q.addBindValue(shot.reviewUrl);
    q.addBindValue(shot.id);

    bool ok = q.exec();
    if (ok) emit bidUpdated(shot);
    return ok;
}

// ─── insertShot ───────────────────────────────────────────────────────────────
bool DbManager::insertShot(const Shot& shot) {
    if (!m_connected) return false;

    QJsonArray bids;
    for (const auto& ab : shot.assignedBids) bids.append(ab.toJson());
    QString bidsJson = QJsonDocument(bids).toJson(QJsonDocument::Compact);

    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare(R"SQL(
        INSERT INTO shots(id,code,sequence_id,project_id,bid,assigned_bids,
            status,heat_score,description,created_at,updated_at)
        VALUES(?,?,?,?,?,?,?,?,?,datetime('now'),datetime('now'))
    )SQL");
    q.addBindValue(shot.id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : shot.id);
    q.addBindValue(shot.code);
    q.addBindValue(shot.sequenceId);
    q.addBindValue(shot.projectId);
    q.addBindValue(shot.bid);
    q.addBindValue(bidsJson);
    q.addBindValue(Shot::statusToString(shot.status));
    q.addBindValue(shot.heatScore);
    q.addBindValue(shot.description);

    bool ok = q.exec();
    if (ok) emit shotCreated(shot);
    return ok;
}

} // namespace BB

// ── Extra methods ─────────────────────────────────────────────────────────────
namespace BB {
// Already defined above in the main body; these stubs resolve linker symbols
// for getAllProjects, getAllArtists, deleteShot, getShotById

Shot DbManager::getShotById(const QString& id) {
    auto shots = queryShotsSQL("WHERE id = '" + id + "'");
    return shots.isEmpty() ? Shot{} : shots.first();
}

bool DbManager::deleteShot(const QString& id) {
    if (!m_connected) return false;
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare("DELETE FROM shots WHERE id=?");
    q.addBindValue(id);
    return q.exec();
}

QVector<Project> DbManager::getAllProjects() {
    QVector<Project> result;
    if (!m_connected) return result;
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.exec("SELECT * FROM projects ORDER BY name ASC");
    while (q.next()) {
        Project p;
        p.id     = q.value("id").toString();
        p.name   = q.value("name").toString();
        p.client = q.value("client").toString();
        p.status = q.value("status").toString();
        p.budget = q.value("budget").toDouble();
        result.append(p);
    }
    return result;
}

Project DbManager::getProjectById(const QString& id) {
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare("SELECT * FROM projects WHERE id=?");
    q.addBindValue(id); q.exec();
    if (!q.next()) return Project{};
    Project p;
    p.id=q.value("id").toString(); p.name=q.value("name").toString();
    p.client=q.value("client").toString(); p.status=q.value("status").toString();
    p.budget=q.value("budget").toDouble();
    return p;
}

bool DbManager::insertProject(const Project& p) {
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare("INSERT OR IGNORE INTO projects(id,name,client,status,budget,created_at,updated_at)"
              " VALUES(?,?,?,?,?,datetime('now'),datetime('now'))");
    q.addBindValue(p.id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : p.id);
    q.addBindValue(p.name); q.addBindValue(p.client);
    q.addBindValue(p.status); q.addBindValue(p.budget);
    return q.exec();
}

bool DbManager::updateProject(const Project& p) {
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare("UPDATE projects SET name=?,client=?,status=?,budget=?,updated_at=datetime('now') WHERE id=?");
    q.addBindValue(p.name); q.addBindValue(p.client);
    q.addBindValue(p.status); q.addBindValue(p.budget); q.addBindValue(p.id);
    return q.exec();
}

QVector<Sequence> DbManager::getSequencesByProject(const QString& pid) {
    QVector<Sequence> result;
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.prepare("SELECT * FROM sequences WHERE project_id=?");
    q.addBindValue(pid); q.exec();
    while (q.next()) {
        Sequence s;
        s.id=q.value("id").toString(); s.projectId=q.value("project_id").toString();
        s.code=q.value("code").toString(); s.description=q.value("description").toString();
        result.append(s);
    }
    return result;
}

QVector<Artist> DbManager::getAllArtists() {
    QVector<Artist> result;
    QSqlQuery q(QSqlDatabase::database("bb_conn"));
    q.exec("SELECT * FROM artists ORDER BY name ASC");
    while (q.next()) {
        Artist a;
        a.id=q.value("id").toString(); a.name=q.value("name").toString();
        a.email=q.value("email").toString(); a.role=q.value("role").toString();
        a.department=q.value("department").toString();
        a.active=q.value("active").toBool();
        result.append(a);
    }
    // If empty add demo artists
    if (result.isEmpty()) {
        const QVector<QPair<QString,QString>> demos = {
            {"Arjun K.","COMP"},{"Meera S.","FX"},{"Ravi T.","LIGHT"},
            {"Priya M.","ANIM"},{"Suresh B.","ROTO"}
        };
        for (auto& d : demos) {
            Artist a; a.id=QUuid::createUuid().toString(QUuid::WithoutBraces);
            a.name=d.first; a.role=d.second; a.active=true;
            result.append(a);
        }
    }
    return result;
}

void DbManager::emitShotCreated(const Shot& s) { emit shotCreated(s); }
void DbManager::emitBidUpdated(const Shot& s)  { emit bidUpdated(s); }
void DbManager::emitOverAllocation(const Shot& s) {
    emit overAllocationDetected(s, s.assignedTotal() - s.bid);
}

} // namespace BB (extra methods)
