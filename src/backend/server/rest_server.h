// =============================================================================
// BLACKBOY Studio OS — REST API Server
// File: src/backend/server/rest_server.h + rest_server.cpp
// Routes: GET/POST/PUT/DELETE for shots, projects, artists, bids
// =============================================================================
#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QHash>
#include <QByteArray>
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <functional>
#include "../../shared/database/db_manager.h"

namespace BB {

// ─── HTTP Request ─────────────────────────────────────────────────────────────
struct HttpRequest {
    QString method;
    QString path;
    QHash<QString,QString> headers;
    QHash<QString,QString> queryParams;
    QHash<QString,QString> pathParams;
    QByteArray body;
    QJsonObject jsonBody() const;
    QString pathSegment(int idx) const;
};

// ─── HTTP Response ────────────────────────────────────────────────────────────
struct HttpResponse {
    int     status  = 200;
    QString contentType = "application/json";
    QByteArray body;
    QHash<QString,QString> headers;

    static HttpResponse ok(const QJsonObject& obj);
    static HttpResponse ok(const QJsonArray& arr);
    static HttpResponse created(const QJsonObject& obj);
    static HttpResponse noContent();
    static HttpResponse error(int code, const QString& msg);
    static HttpResponse notFound(const QString& resource);
    static HttpResponse badRequest(const QString& msg);
    static HttpResponse unauthorized();

    QByteArray toBytes() const;
};

// ─── Route handler type ───────────────────────────────────────────────────────
using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

// ─── RestServer ───────────────────────────────────────────────────────────────
class RestServer : public QObject {
    Q_OBJECT

public:
    explicit RestServer(DbManager* db, QObject* parent = nullptr);

    bool listen(const QHostAddress& addr, quint16 port);
    void close();

private slots:
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();

private:
    void registerRoutes();
    void addRoute(const QString& method, const QString& pattern, RouteHandler handler);

    HttpRequest  parseRequest(const QByteArray& raw);
    HttpResponse dispatch(const HttpRequest& req);
    bool         matchRoute(const QString& pattern, const QString& path,
                             QHash<QString,QString>& params);

    // ── Route handlers ────────────────────────────────────────────────────────

    // Shots
    HttpResponse handleGetShots   (const HttpRequest& req);
    HttpResponse handleGetShot    (const HttpRequest& req);
    HttpResponse handleCreateShot (const HttpRequest& req);
    HttpResponse handleUpdateShot (const HttpRequest& req);
    HttpResponse handleDeleteShot (const HttpRequest& req);

    // Bids
    HttpResponse handleAutoDistribute(const HttpRequest& req);
    HttpResponse handleScaleBids     (const HttpRequest& req);
    HttpResponse handleValidateBids  (const HttpRequest& req);
    HttpResponse handleGetHeatmap    (const HttpRequest& req);

    // Projects
    HttpResponse handleGetProjects  (const HttpRequest& req);
    HttpResponse handleGetProject   (const HttpRequest& req);
    HttpResponse handleCreateProject(const HttpRequest& req);
    HttpResponse handleUpdateProject(const HttpRequest& req);

    // Artists
    HttpResponse handleGetArtists (const HttpRequest& req);

    // System
    HttpResponse handleHealth     (const HttpRequest& req);
    HttpResponse handleVersion    (const HttpRequest& req);

    // Auth
    HttpResponse handleLogin      (const HttpRequest& req);
    HttpResponse handleLogout     (const HttpRequest& req);

    struct Route {
        QString      method;
        QString      pattern;
        RouteHandler handler;
    };

    QTcpServer*         m_server = nullptr;
    DbManager*          m_db     = nullptr;
    QList<Route>        m_routes;
    QHash<QTcpSocket*, QByteArray> m_buffers;
};

} // namespace BB

// =============================================================================
// IMPLEMENTATION
// =============================================================================
#include "rest_server.h"
#include "../../shared/models/bid_engine.h"
#include <QJsonDocument>
#include <QUrlQuery>
#include <QUrl>
#include <QDateTime>
#include <QDebug>

namespace BB {

// ─── HttpRequest ──────────────────────────────────────────────────────────────
QJsonObject HttpRequest::jsonBody() const {
    QJsonDocument doc = QJsonDocument::fromJson(body);
    return doc.isObject() ? doc.object() : QJsonObject{};
}

QString HttpRequest::pathSegment(int idx) const {
    QStringList parts = path.split('/', Qt::SkipEmptyParts);
    return (idx >= 0 && idx < parts.size()) ? parts[idx] : QString{};
}

// ─── HttpResponse ─────────────────────────────────────────────────────────────
HttpResponse HttpResponse::ok(const QJsonObject& obj) {
    HttpResponse r;
    r.status = 200;
    r.body   = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::ok(const QJsonArray& arr) {
    HttpResponse r;
    r.status = 200;
    r.body   = QJsonDocument(arr).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::created(const QJsonObject& obj) {
    HttpResponse r;
    r.status = 201;
    r.body   = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::noContent() {
    HttpResponse r;
    r.status = 204;
    return r;
}

HttpResponse HttpResponse::error(int code, const QString& msg) {
    HttpResponse r;
    r.status = code;
    r.body   = QJsonDocument(QJsonObject{{"error", msg}}).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::notFound(const QString& resource) {
    return error(404, resource + " not found");
}

HttpResponse HttpResponse::badRequest(const QString& msg) {
    return error(400, msg);
}

HttpResponse HttpResponse::unauthorized() {
    return error(401, "Unauthorized");
}

QByteArray HttpResponse::toBytes() const {
    static const QHash<int,QString> statusText = {
        {200,"OK"},{201,"Created"},{204,"No Content"},
        {400,"Bad Request"},{401,"Unauthorized"},{403,"Forbidden"},
        {404,"Not Found"},{409,"Conflict"},{500,"Internal Server Error"}
    };
    QString txt = statusText.value(status, "Unknown");

    QByteArray resp;
    resp += QString("HTTP/1.1 %1 %2\r\n").arg(status).arg(txt).toUtf8();
    resp += "Content-Type: application/json; charset=utf-8\r\n";
    resp += "Access-Control-Allow-Origin: *\r\n";
    resp += "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    resp += "Access-Control-Allow-Headers: Content-Type, Authorization\r\n";
    resp += QString("Content-Length: %1\r\n").arg(body.size()).toUtf8();
    resp += "X-Server: BBStudioOS/1.0.0\r\n";
    for (auto it = headers.begin(); it != headers.end(); ++it)
        resp += QString("%1: %2\r\n").arg(it.key()).arg(it.value()).toUtf8();
    resp += "\r\n";
    resp += body;
    return resp;
}

// ─── RestServer ───────────────────────────────────────────────────────────────
RestServer::RestServer(DbManager* db, QObject* parent)
    : QObject(parent), m_db(db)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &RestServer::onNewConnection);
    registerRoutes();
}

bool RestServer::listen(const QHostAddress& addr, quint16 port) {
    return m_server->listen(addr, port);
}

void RestServer::close() { m_server->close(); }

// ─── registerRoutes ───────────────────────────────────────────────────────────
void RestServer::registerRoutes() {
    // System
    addRoute("GET",  "/api/v1/health",   [this](auto& r){ return handleHealth(r); });
    addRoute("GET",  "/api/v1/version",  [this](auto& r){ return handleVersion(r); });

    // Auth
    addRoute("POST", "/api/v1/auth/login",  [this](auto& r){ return handleLogin(r); });
    addRoute("POST", "/api/v1/auth/logout", [this](auto& r){ return handleLogout(r); });

    // Projects
    addRoute("GET",  "/api/v1/projects",        [this](auto& r){ return handleGetProjects(r); });
    addRoute("GET",  "/api/v1/projects/:id",    [this](auto& r){ return handleGetProject(r); });
    addRoute("POST", "/api/v1/projects",        [this](auto& r){ return handleCreateProject(r); });
    addRoute("PUT",  "/api/v1/projects/:id",    [this](auto& r){ return handleUpdateProject(r); });

    // Shots
    addRoute("GET",    "/api/v1/shots",       [this](auto& r){ return handleGetShots(r); });
    addRoute("GET",    "/api/v1/shots/:id",   [this](auto& r){ return handleGetShot(r); });
    addRoute("POST",   "/api/v1/shots",       [this](auto& r){ return handleCreateShot(r); });
    addRoute("PUT",    "/api/v1/shots/:id",   [this](auto& r){ return handleUpdateShot(r); });
    addRoute("DELETE", "/api/v1/shots/:id",   [this](auto& r){ return handleDeleteShot(r); });

    // Bid Engine endpoints
    addRoute("POST", "/api/v1/bids/auto-distribute",    [this](auto& r){ return handleAutoDistribute(r); });
    addRoute("POST", "/api/v1/bids/scale-proportional", [this](auto& r){ return handleScaleBids(r); });
    addRoute("POST", "/api/v1/bids/validate",           [this](auto& r){ return handleValidateBids(r); });
    addRoute("GET",  "/api/v1/bids/heatmap/:projectId", [this](auto& r){ return handleGetHeatmap(r); });

    // Artists
    addRoute("GET",  "/api/v1/artists",  [this](auto& r){ return handleGetArtists(r); });

    qDebug() << "[REST] Registered" << m_routes.size() << "routes";
}

void RestServer::addRoute(const QString& method, const QString& pattern, RouteHandler handler) {
    m_routes.append({method.toUpper(), pattern, handler});
}

// ─── TCP connection handling ──────────────────────────────────────────────────
void RestServer::onNewConnection() {
    QTcpSocket* socket = m_server->nextPendingConnection();
    m_buffers[socket] = QByteArray{};
    connect(socket, &QTcpSocket::readyRead,    this, &RestServer::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &RestServer::onClientDisconnected);
}

void RestServer::onReadyRead() {
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    m_buffers[socket] += socket->readAll();
    QByteArray& buf = m_buffers[socket];

    // Wait for full HTTP request (ends with \r\n\r\n + Content-Length body)
    int headerEnd = buf.indexOf("\r\n\r\n");
    if (headerEnd < 0) return;

    HttpRequest req  = parseRequest(buf);
    HttpResponse res = dispatch(req);
    socket->write(res.toBytes());
    socket->flush();
    socket->disconnectFromHost();
}

void RestServer::onClientDisconnected() {
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket) {
        m_buffers.remove(socket);
        socket->deleteLater();
    }
}

// ─── parseRequest ─────────────────────────────────────────────────────────────
HttpRequest RestServer::parseRequest(const QByteArray& raw) {
    HttpRequest req;
    QList<QByteArray> lines = raw.split('\n');
    if (lines.isEmpty()) return req;

    // Request line: "GET /path?query HTTP/1.1"
    QList<QByteArray> first = lines[0].trimmed().split(' ');
    if (first.size() >= 2) {
        req.method = QString::fromUtf8(first[0]).toUpper();
        QString fullPath = QString::fromUtf8(first[1]);
        QUrl url("http://localhost" + fullPath);
        req.path = url.path();

        QUrlQuery q(url.query());
        for (const auto& item : q.queryItems())
            req.queryParams[item.first] = item.second;
    }

    // Headers
    int bodyStart = 0;
    for (int i = 1; i < lines.size(); ++i) {
        QString line = QString::fromUtf8(lines[i]).trimmed();
        if (line.isEmpty()) { bodyStart = i + 1; break; }
        int col = line.indexOf(':');
        if (col > 0)
            req.headers[line.left(col).trimmed().toLower()] =
                        line.mid(col + 1).trimmed();
    }

    // Body
    if (bodyStart > 0 && bodyStart < lines.size()) {
        QByteArray body;
        for (int i = bodyStart; i < lines.size(); ++i)
            body += lines[i] + "\n";
        req.body = body.trimmed();
    }

    return req;
}

// ─── dispatch ─────────────────────────────────────────────────────────────────
HttpResponse RestServer::dispatch(const HttpRequest& req) {
    if (req.method == "OPTIONS") {
        HttpResponse r;
        r.status = 204;
        return r;
    }

    for (auto& route : m_routes) {
        if (route.method != req.method) continue;
        QHash<QString,QString> params;
        if (matchRoute(route.pattern, req.path, params)) {
            HttpRequest mReq = req;
            mReq.pathParams  = params;
            return route.handler(mReq);
        }
    }
    return HttpResponse::notFound("Endpoint " + req.method + " " + req.path);
}

bool RestServer::matchRoute(const QString& pattern, const QString& path,
                             QHash<QString,QString>& params)
{
    QStringList patParts  = pattern.split('/', Qt::SkipEmptyParts);
    QStringList pathParts = path.split('/', Qt::SkipEmptyParts);
    if (patParts.size() != pathParts.size()) return false;

    for (int i = 0; i < patParts.size(); ++i) {
        if (patParts[i].startsWith(':'))
            params[patParts[i].mid(1)] = pathParts[i];
        else if (patParts[i] != pathParts[i])
            return false;
    }
    return true;
}

// ═══════════════════════════════════════════════════════════════════════════════
// ROUTE HANDLERS
// ═══════════════════════════════════════════════════════════════════════════════

// ─── System ──────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleHealth(const HttpRequest&) {
    return HttpResponse::ok(QJsonObject{
        {"status",    "healthy"},
        {"version",   "1.0.0"},
        {"db",        m_db->isConnected() ? "connected" : "disconnected"},
        {"db_mode",   m_db->currentMode() == DbManager::Mode::MongoDB ? "mongodb" : "sqlite"},
        {"timestamp", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
    });
}

HttpResponse RestServer::handleVersion(const HttpRequest&) {
    return HttpResponse::ok(QJsonObject{
        {"app",      "BLACKBOY Studio OS"},
        {"version",  "1.0.0"},
        {"build",    __DATE__ " " __TIME__},
        {"platform", QSysInfo::prettyProductName()}
    });
}

// ─── Auth ────────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleLogin(const HttpRequest& req) {
    QJsonObject body = req.jsonBody();
    QString user = body["username"].toString();
    QString pass = body["password"].toString();

    // Simple demo auth — replace with real JWT in production
    if (user.isEmpty() || pass.isEmpty())
        return HttpResponse::badRequest("username and password required");

    // TODO: validate against users collection
    QString token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return HttpResponse::ok(QJsonObject{
        {"token",      token},
        {"expires_at", QDateTime::currentDateTimeUtc().addDays(1).toString(Qt::ISODate)},
        {"user",       QJsonObject{{"username", user}, {"role", "producer"}}}
    });
}

HttpResponse RestServer::handleLogout(const HttpRequest&) {
    return HttpResponse::ok(QJsonObject{{"message", "Logged out"}});
}

// ─── Projects ────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleGetProjects(const HttpRequest&) {
    QVector<Project> projects = m_db->getAllProjects();
    QJsonArray arr;
    for (const auto& p : projects) arr.append(p.toJson());
    return HttpResponse::ok(arr);
}

HttpResponse RestServer::handleGetProject(const HttpRequest& req) {
    QString id = req.pathParams["id"];
    Project p  = m_db->getProjectById(id);
    if (p.id.isEmpty()) return HttpResponse::notFound("Project");
    return HttpResponse::ok(p.toJson());
}

HttpResponse RestServer::handleCreateProject(const HttpRequest& req) {
    Project p = Project::fromJson(req.jsonBody());
    if (p.name.isEmpty()) return HttpResponse::badRequest("name is required");
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!m_db->insertProject(p)) return HttpResponse::error(500, "Failed to create project");
    return HttpResponse::created(p.toJson());
}

HttpResponse RestServer::handleUpdateProject(const HttpRequest& req) {
    Project p = Project::fromJson(req.jsonBody());
    p.id = req.pathParams["id"];
    if (!m_db->updateProject(p)) return HttpResponse::error(500, "Update failed");
    return HttpResponse::ok(p.toJson());
}

// ─── Shots ───────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleGetShots(const HttpRequest& req) {
    QString projectId = req.queryParams.value("project_id", "");
    QVector<Shot> shots = m_db->getAllShots(projectId);

    // Compute heat scores
    double avg = BidEngine::projectAverageBid(shots);
    QJsonArray arr;
    for (auto s : shots) {
        s.heatScore = BidEngine::calculateHeatScore(s.bid, avg);
        arr.append(s.toJson());
    }
    return HttpResponse::ok(arr);
}

HttpResponse RestServer::handleGetShot(const HttpRequest& req) {
    QString id = req.pathParams["id"];
    Shot s     = m_db->getShotById(id);
    if (s.id.isEmpty()) return HttpResponse::notFound("Shot");
    return HttpResponse::ok(s.toJson());
}

HttpResponse RestServer::handleCreateShot(const HttpRequest& req) {
    Shot s = Shot::fromJson(req.jsonBody());
    if (s.code.isEmpty()) return HttpResponse::badRequest("shot_code is required");
    s.id        = QUuid::createUuid().toString(QUuid::WithoutBraces);
    s.createdAt = QDateTime::currentDateTimeUtc();
    s.updatedAt = s.createdAt;
    if (!m_db->insertShot(s)) return HttpResponse::error(500, "Failed to create shot");
    return HttpResponse::created(s.toJson());
}

HttpResponse RestServer::handleUpdateShot(const HttpRequest& req) {
    Shot s = Shot::fromJson(req.jsonBody());
    s.id   = req.pathParams["id"];
    s.updatedAt = QDateTime::currentDateTimeUtc();

    // Validate bids
    ValidationResult vr = BidEngine::validateBids(s.bid, s.assignedBids);
    if (!vr.valid) {
        return HttpResponse::error(409, vr.message);
    }
    if (!m_db->updateShot(s)) return HttpResponse::error(500, "Update failed");
    return HttpResponse::ok(s.toJson());
}

HttpResponse RestServer::handleDeleteShot(const HttpRequest& req) {
    QString id = req.pathParams["id"];
    if (!m_db->deleteShot(id)) return HttpResponse::notFound("Shot");
    return HttpResponse::noContent();
}

// ─── Bid Engine API ───────────────────────────────────────────────────────────

// POST /api/v1/bids/auto-distribute
// Body: { "shot_bid": 2.0, "artist_count": 3 }
// Response: { "bids": [0.67, 0.67, 0.66] }
HttpResponse RestServer::handleAutoDistribute(const HttpRequest& req) {
    QJsonObject body   = req.jsonBody();
    double shotBid     = body["shot_bid"].toDouble();
    int    artistCount = body["artist_count"].toInt();

    if (shotBid <= 0)      return HttpResponse::badRequest("shot_bid must be > 0");
    if (artistCount <= 0)  return HttpResponse::badRequest("artist_count must be > 0");

    QVector<double> bids = BidEngine::autoDistribute(shotBid, artistCount);

    QJsonArray arr;
    double total = 0.0;
    for (double b : bids) { arr.append(b); total += b; }

    return HttpResponse::ok(QJsonObject{
        {"shot_bid",     shotBid},
        {"artist_count", artistCount},
        {"bids",         arr},
        {"total",        BidEngine::round2(total)},
        {"algorithm",    "equal_distribution"}
    });
}

// POST /api/v1/bids/scale-proportional
// Body: { "old_bids": [1.5, 0.5], "new_shot_bid": 1.0 }
// Response: { "new_bids": [0.75, 0.25] }
HttpResponse RestServer::handleScaleBids(const HttpRequest& req) {
    QJsonObject body   = req.jsonBody();
    double newShotBid  = body["new_shot_bid"].toDouble();
    QJsonArray oldArr  = body["old_bids"].toArray();

    if (newShotBid <= 0) return HttpResponse::badRequest("new_shot_bid must be > 0");
    if (oldArr.isEmpty()) return HttpResponse::badRequest("old_bids required");

    QVector<double> oldBids;
    double oldTotal = 0.0;
    for (const auto& v : oldArr) { oldBids.append(v.toDouble()); oldTotal += v.toDouble(); }

    QVector<double> newBids = BidEngine::scaleBids(oldBids, newShotBid);
    QJsonArray newArr;
    for (double b : newBids) newArr.append(b);

    return HttpResponse::ok(QJsonObject{
        {"old_bids",     oldArr},
        {"old_total",    BidEngine::round2(oldTotal)},
        {"new_shot_bid", newShotBid},
        {"new_bids",     newArr},
        {"new_total",    BidEngine::round2(newShotBid)},
        {"algorithm",    "proportional_scaling"}
    });
}

// POST /api/v1/bids/validate
// Body: { "shot_bid": 2.0, "assigned_bids": [{...}] }
HttpResponse RestServer::handleValidateBids(const HttpRequest& req) {
    QJsonObject body   = req.jsonBody();
    double shotBid     = body["shot_bid"].toDouble();
    QJsonArray bidsArr = body["assigned_bids"].toArray();

    QVector<ArtistBid> bids;
    for (const auto& v : bidsArr)
        bids.append(ArtistBid::fromJson(v.toObject()));

    ValidationResult vr = BidEngine::validateBids(shotBid, bids);
    return HttpResponse::ok(QJsonObject{
        {"valid",        vr.valid},
        {"shot_bid",     vr.shotBid},
        {"assigned_sum", vr.assignedSum},
        {"over_amount",  vr.overAmount},
        {"remaining",    BidEngine::round2(shotBid - vr.assignedSum)},
        {"utilisation",  shotBid > 0 ? BidEngine::round2(vr.assignedSum / shotBid * 100.0) : 0.0},
        {"message",      vr.message}
    });
}

// GET /api/v1/bids/heatmap/:projectId
HttpResponse RestServer::handleGetHeatmap(const HttpRequest& req) {
    QString projectId = req.pathParams["projectId"];
    QVector<Shot> shots = m_db->getAllShots(projectId);
    if (shots.isEmpty()) return HttpResponse::notFound("Project shots");

    double avg = BidEngine::projectAverageBid(shots);
    QJsonArray cells;
    for (const auto& s : shots) {
        double score = BidEngine::calculateHeatScore(s.bid, avg);
        int    level = BidEngine::heatLevel(score);
        cells.append(QJsonObject{
            {"shot_id",   s.id},
            {"shot_code", s.code},
            {"bid",       s.bid},
            {"heat_score",score},
            {"heat_level",level},
            {"heat_name", BidEngine::heatLevelName(level)},
            {"status",    Shot::statusToString(s.status)}
        });
    }
    return HttpResponse::ok(QJsonObject{
        {"project_id",  projectId},
        {"average_bid", avg},
        {"shots",       cells},
        {"count",       shots.size()}
    });
}

// ─── Artists ─────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleGetArtists(const HttpRequest&) {
    QVector<Artist> artists = m_db->getAllArtists();
    QJsonArray arr;
    for (const auto& a : artists) arr.append(a.toJson());
    return HttpResponse::ok(arr);
}

} // namespace BB
