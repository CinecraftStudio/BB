// =============================================================================
// BLACKBOY Studio OS — REST HTTP Server
// File: src/backend/rest/rest_server.h + .cpp
// Endpoints:
//   GET    /api/v1/shots
//   GET    /api/v1/shots/:id
//   POST   /api/v1/shots
//   PUT    /api/v1/shots/:id
//   DELETE /api/v1/shots/:id
//   GET    /api/v1/projects
//   POST   /api/v1/projects
//   GET    /api/v1/artists
//   POST   /api/v1/bids/validate
//   POST   /api/v1/bids/distribute
//   POST   /api/v1/bids/scale
//   GET    /api/v1/heatmap/:projectId
//   POST   /api/v1/auth/login
//   POST   /api/v1/auth/refresh
//   GET    /api/v1/license/validate
//   GET    /health
// =============================================================================
#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QHash>
#include <QJsonObject>
#include <QJsonDocument>
#include <functional>
#include "../../shared/database/db_manager.h"
#include "../../shared/models/bid_engine.h"

namespace BB {

class WsServer;
class NotificationService;

// ─── HttpRequest ──────────────────────────────────────────────────────────────
struct HttpRequest {
    QString method;           // GET POST PUT DELETE PATCH
    QString path;             // /api/v1/shots
    QHash<QString,QString> headers;
    QHash<QString,QString> queryParams;
    QHash<QString,QString> pathParams;  // extracted from route template
    QByteArray body;
    QString clientIp;

    QJsonObject bodyJson() const;
    QString authToken() const;
    bool isAuthenticated() const;
};

// ─── HttpResponse ─────────────────────────────────────────────────────────────
struct HttpResponse {
    int     statusCode  = 200;
    QString contentType = "application/json";
    QHash<QString,QString> headers;
    QByteArray body;

    static HttpResponse ok(const QJsonObject& json);
    static HttpResponse ok(const QJsonArray& arr);
    static HttpResponse created(const QJsonObject& json);
    static HttpResponse noContent();
    static HttpResponse badRequest(const QString& msg);
    static HttpResponse unauthorized(const QString& msg = "Unauthorized");
    static HttpResponse notFound(const QString& msg = "Not found");
    static HttpResponse conflict(const QString& msg);
    static HttpResponse internalError(const QString& msg);

    QByteArray toRawHttp() const;
};

// ─── Route ────────────────────────────────────────────────────────────────────
using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

struct Route {
    QString      method;
    QString      pattern;   // e.g. "/api/v1/shots/:id"
    RouteHandler handler;
    bool         requiresAuth = true;
};

// ─── RestServer ───────────────────────────────────────────────────────────────
class RestServer : public QObject {
    Q_OBJECT

public:
    explicit RestServer(quint16 port,
                        DbManager* db,
                        WsServer* ws,
                        NotificationService* notif,
                        QObject* parent = nullptr);

    bool start();
    void stop();
    bool isRunning() const;

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();

private:
    // ── Route registration ───────────────────────────────────────────────────
    void registerRoutes();

    // ── Route handlers ───────────────────────────────────────────────────────

    // Shots
    HttpResponse handleGetShots(const HttpRequest& req);
    HttpResponse handleGetShot(const HttpRequest& req);
    HttpResponse handleCreateShot(const HttpRequest& req);
    HttpResponse handleUpdateShot(const HttpRequest& req);
    HttpResponse handleDeleteShot(const HttpRequest& req);

    // Projects
    HttpResponse handleGetProjects(const HttpRequest& req);
    HttpResponse handleCreateProject(const HttpRequest& req);

    // Artists
    HttpResponse handleGetArtists(const HttpRequest& req);

    // Bid Engine API
    HttpResponse handleValidateBids(const HttpRequest& req);
    HttpResponse handleAutoDistribute(const HttpRequest& req);
    HttpResponse handleScaleBids(const HttpRequest& req);
    HttpResponse handleGetHeatmap(const HttpRequest& req);

    // Auth
    HttpResponse handleLogin(const HttpRequest& req);
    HttpResponse handleRefreshToken(const HttpRequest& req);

    // License
    HttpResponse handleValidateLicense(const HttpRequest& req);

    // Health
    HttpResponse handleHealth(const HttpRequest& req);

    // ── Routing internals ────────────────────────────────────────────────────
    HttpRequest  parseRequest(const QByteArray& raw);
    HttpResponse dispatch(const HttpRequest& req);
    bool matchRoute(const QString& pattern, const QString& path,
                    QHash<QString,QString>& params) const;
    bool verifyToken(const QString& token) const;

    void sendResponse(QTcpSocket* socket, const HttpResponse& resp);
    void addCorsHeaders(HttpResponse& resp) const;

    // ── State ────────────────────────────────────────────────────────────────
    QTcpServer*          m_server   = nullptr;
    QList<Route>         m_routes;
    quint16              m_port;
    DbManager*           m_db       = nullptr;
    WsServer*            m_ws       = nullptr;
    NotificationService* m_notif    = nullptr;
    BidEngine            m_engine;

    QHash<QTcpSocket*, QByteArray> m_buffers;
};

} // namespace BB

// =============================================================================
// Implementation
// =============================================================================
#include "rest_server.h"
#include "../ws/ws_server.h"
#include "../notifications/notification_service.h"
#include <QTcpSocket>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDateTime>
#include <QHostAddress>
#include <QCryptographicHash>
#include <QUuid>
#include <QDebug>

namespace BB {

// ─── HttpRequest helpers ──────────────────────────────────────────────────────
QJsonObject HttpRequest::bodyJson() const {
    return QJsonDocument::fromJson(body).object();
}

QString HttpRequest::authToken() const {
    QString auth = headers.value("Authorization",
                   headers.value("authorization", ""));
    if (auth.startsWith("Bearer ", Qt::CaseInsensitive))
        return auth.mid(7).trimmed();
    return {};
}

bool HttpRequest::isAuthenticated() const {
    return !authToken().isEmpty(); // In production: verify JWT
}

// ─── HttpResponse builders ────────────────────────────────────────────────────
HttpResponse HttpResponse::ok(const QJsonObject& json) {
    HttpResponse r;
    r.statusCode = 200;
    r.body = QJsonDocument(json).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::ok(const QJsonArray& arr) {
    HttpResponse r;
    r.statusCode = 200;
    r.body = QJsonDocument(arr).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::created(const QJsonObject& json) {
    HttpResponse r;
    r.statusCode = 201;
    r.body = QJsonDocument(json).toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::noContent() {
    HttpResponse r; r.statusCode = 204; return r;
}

HttpResponse HttpResponse::badRequest(const QString& msg) {
    HttpResponse r;
    r.statusCode = 400;
    r.body = QJsonDocument(QJsonObject{{"error", msg},{"code",400}})
             .toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::unauthorized(const QString& msg) {
    HttpResponse r;
    r.statusCode = 401;
    r.body = QJsonDocument(QJsonObject{{"error", msg},{"code",401}})
             .toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::notFound(const QString& msg) {
    HttpResponse r;
    r.statusCode = 404;
    r.body = QJsonDocument(QJsonObject{{"error", msg},{"code",404}})
             .toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::conflict(const QString& msg) {
    HttpResponse r;
    r.statusCode = 409;
    r.body = QJsonDocument(QJsonObject{{"error", msg},{"code",409}})
             .toJson(QJsonDocument::Compact);
    return r;
}

HttpResponse HttpResponse::internalError(const QString& msg) {
    HttpResponse r;
    r.statusCode = 500;
    r.body = QJsonDocument(QJsonObject{{"error", msg},{"code",500}})
             .toJson(QJsonDocument::Compact);
    return r;
}

QByteArray HttpResponse::toRawHttp() const {
    static const QHash<int,QString> STATUS_TEXT = {
        {200,"OK"},{201,"Created"},{204,"No Content"},
        {400,"Bad Request"},{401,"Unauthorized"},{403,"Forbidden"},
        {404,"Not Found"},{409,"Conflict"},{500,"Internal Server Error"}
    };
    QString statusText = STATUS_TEXT.value(statusCode, "Unknown");
    QByteArray raw;
    raw += QString("HTTP/1.1 %1 %2\r\n").arg(statusCode).arg(statusText).toUtf8();
    raw += "Content-Type: " + contentType.toUtf8() + "\r\n";
    raw += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    raw += "Access-Control-Allow-Origin: *\r\n";
    raw += "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, PATCH, OPTIONS\r\n";
    raw += "Access-Control-Allow-Headers: Authorization, Content-Type\r\n";
    raw += "Server: BBStudioOS/1.0\r\n";
    raw += "X-Content-Type-Options: nosniff\r\n";
    for (auto it = headers.begin(); it != headers.end(); ++it)
        raw += (it.key() + ": " + it.value() + "\r\n").toUtf8();
    raw += "\r\n";
    raw += body;
    return raw;
}

// ─── RestServer ───────────────────────────────────────────────────────────────
RestServer::RestServer(quint16 port, DbManager* db, WsServer* ws,
                       NotificationService* notif, QObject* parent)
    : QObject(parent), m_port(port), m_db(db), m_ws(ws), m_notif(notif)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection,
            this,     &RestServer::onNewConnection);
    registerRoutes();
}

bool RestServer::start() {
    if (!m_server->listen(QHostAddress::Any, m_port)) {
        qCritical() << "[REST] Failed to listen:" << m_server->errorString();
        return false;
    }
    return true;
}

void RestServer::stop() {
    m_server->close();
    qDebug() << "[REST] Server stopped";
}

bool RestServer::isRunning() const { return m_server->isListening(); }

// ─── Route registration ───────────────────────────────────────────────────────
void RestServer::registerRoutes() {
    using std::bind; using std::placeholders::_1;

    // Health (no auth)
    m_routes.append({"GET","/health",
        [this](const HttpRequest& r){ return handleHealth(r); }, false});

    // Shots
    m_routes.append({"GET",  "/api/v1/shots",
        [this](const HttpRequest& r){ return handleGetShots(r); }});
    m_routes.append({"GET",  "/api/v1/shots/:id",
        [this](const HttpRequest& r){ return handleGetShot(r); }});
    m_routes.append({"POST", "/api/v1/shots",
        [this](const HttpRequest& r){ return handleCreateShot(r); }});
    m_routes.append({"PUT",  "/api/v1/shots/:id",
        [this](const HttpRequest& r){ return handleUpdateShot(r); }});
    m_routes.append({"DELETE","/api/v1/shots/:id",
        [this](const HttpRequest& r){ return handleDeleteShot(r); }});

    // Projects
    m_routes.append({"GET", "/api/v1/projects",
        [this](const HttpRequest& r){ return handleGetProjects(r); }});
    m_routes.append({"POST","/api/v1/projects",
        [this](const HttpRequest& r){ return handleCreateProject(r); }});

    // Artists
    m_routes.append({"GET", "/api/v1/artists",
        [this](const HttpRequest& r){ return handleGetArtists(r); }});

    // Bid Engine
    m_routes.append({"POST","/api/v1/bids/validate",
        [this](const HttpRequest& r){ return handleValidateBids(r); }});
    m_routes.append({"POST","/api/v1/bids/distribute",
        [this](const HttpRequest& r){ return handleAutoDistribute(r); }});
    m_routes.append({"POST","/api/v1/bids/scale",
        [this](const HttpRequest& r){ return handleScaleBids(r); }});
    m_routes.append({"GET", "/api/v1/heatmap/:projectId",
        [this](const HttpRequest& r){ return handleGetHeatmap(r); }});

    // Auth
    m_routes.append({"POST","/api/v1/auth/login",
        [this](const HttpRequest& r){ return handleLogin(r); }, false});
    m_routes.append({"POST","/api/v1/auth/refresh",
        [this](const HttpRequest& r){ return handleRefreshToken(r); }, false});

    // License
    m_routes.append({"GET", "/api/v1/license/validate",
        [this](const HttpRequest& r){ return handleValidateLicense(r); }});
}

// ─── Connection handling ──────────────────────────────────────────────────────
void RestServer::onNewConnection() {
    while (m_server->hasPendingConnections()) {
        QTcpSocket* socket = m_server->nextPendingConnection();
        m_buffers[socket] = QByteArray();
        connect(socket, &QTcpSocket::readyRead,
                this,   &RestServer::onReadyRead);
        connect(socket, &QTcpSocket::disconnected,
                this,   &RestServer::onDisconnected);
    }
}

void RestServer::onReadyRead() {
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    m_buffers[socket] += socket->readAll();
    QByteArray& buf = m_buffers[socket];

    // Check for complete HTTP request (double CRLF)
    int headerEnd = buf.indexOf("\r\n\r\n");
    if (headerEnd < 0) return;

    HttpRequest req = parseRequest(buf);
    req.clientIp = socket->peerAddress().toString();

    HttpResponse resp = dispatch(req);
    sendResponse(socket, resp);

    buf.clear();
    socket->close();
}

void RestServer::onDisconnected() {
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket) {
        m_buffers.remove(socket);
        socket->deleteLater();
    }
}

// ─── Parse raw HTTP ───────────────────────────────────────────────────────────
HttpRequest RestServer::parseRequest(const QByteArray& raw) {
    HttpRequest req;
    QList<QByteArray> lines = raw.split('\n');
    if (lines.isEmpty()) return req;

    // Request line: "GET /path HTTP/1.1"
    QList<QByteArray> reqLine = lines[0].trimmed().split(' ');
    if (reqLine.size() >= 2) {
        req.method = QString::fromUtf8(reqLine[0]).toUpper();
        QString fullPath = QString::fromUtf8(reqLine[1]);

        // Split path and query
        int qmark = fullPath.indexOf('?');
        if (qmark >= 0) {
            req.path = fullPath.left(qmark);
            QString qs = fullPath.mid(qmark + 1);
            for (const auto& pair : qs.split('&')) {
                auto kv = pair.split('=');
                if (kv.size() == 2)
                    req.queryParams[kv[0]] = kv[1];
            }
        } else {
            req.path = fullPath;
        }
    }

    // Headers
    bool inBody = false;
    int bodyStart = 0;
    for (int i = 1; i < lines.size(); ++i) {
        QByteArray line = lines[i].trimmed();
        if (line.isEmpty()) { bodyStart = i + 1; inBody = true; break; }
        int colon = line.indexOf(':');
        if (colon > 0) {
            QString k = QString::fromUtf8(line.left(colon)).trimmed().toLower();
            QString v = QString::fromUtf8(line.mid(colon + 1)).trimmed();
            req.headers[k] = v;
        }
    }

    // Body
    if (inBody) {
        for (int i = bodyStart; i < lines.size(); ++i)
            req.body += lines[i];
        if (!req.body.isEmpty() && req.body.endsWith('\r'))
            req.body.chop(1);
    }

    return req;
}

// ─── Route dispatch ───────────────────────────────────────────────────────────
HttpResponse RestServer::dispatch(const HttpRequest& req) {
    // Handle CORS preflight
    if (req.method == "OPTIONS") {
        HttpResponse r; r.statusCode = 204; return r;
    }

    for (const auto& route : m_routes) {
        if (route.method != req.method) continue;

        QHash<QString,QString> params;
        if (!matchRoute(route.pattern, req.path, params)) continue;

        // Check auth
        if (route.requiresAuth && !req.isAuthenticated())
            return HttpResponse::unauthorized();

        // Inject path params
        HttpRequest enriched = req;
        enriched.pathParams  = params;

        try {
            return route.handler(enriched);
        } catch (const std::exception& e) {
            qWarning() << "[REST] Handler exception:" << e.what();
            return HttpResponse::internalError(e.what());
        }
    }

    return HttpResponse::notFound(
        QString("Route not found: %1 %2").arg(req.method).arg(req.path));
}

bool RestServer::matchRoute(const QString& pattern, const QString& path,
                             QHash<QString,QString>& params) const
{
    QStringList pParts = pattern.split('/');
    QStringList rParts = path.split('/');
    if (pParts.size() != rParts.size()) return false;

    for (int i = 0; i < pParts.size(); ++i) {
        if (pParts[i].startsWith(':'))
            params[pParts[i].mid(1)] = rParts[i];
        else if (pParts[i] != rParts[i])
            return false;
    }
    return true;
}

void RestServer::sendResponse(QTcpSocket* socket, const HttpResponse& resp) {
    socket->write(resp.toRawHttp());
    socket->flush();
}

// ─── Route handlers ───────────────────────────────────────────────────────────

HttpResponse RestServer::handleHealth(const HttpRequest&) {
    return HttpResponse::ok(QJsonObject{
        {"status",  "ok"},
        {"version", "1.0.0"},
        {"service", "BBStudioOS-Server"},
        {"db",      m_db->isConnected() ? "connected" : "disconnected"},
        {"time",    QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}
    });
}

// ── GET /api/v1/shots?projectId=xxx ──────────────────────────────────────────
HttpResponse RestServer::handleGetShots(const HttpRequest& req) {
    QString projectId = req.queryParams.value("projectId", "");
    QVector<Shot> shots = m_db->getAllShots(projectId);

    QJsonArray arr;
    double total = 0.0;
    for (const auto& s : shots) {
        total += s.bid;
        arr.append(s.toJson());
    }

    double avgBid = shots.isEmpty() ? 0.0 : total / shots.size();

    // Recalculate heat scores with current average
    QJsonArray enriched;
    for (auto obj : arr) {
        QJsonObject s = obj.toObject();
        double hs = BidEngine::calculateHeatScore(s["bid"].toDouble(), avgBid);
        s["heat_score"] = hs;
        s["heat_level"] = BidEngine::heatLevelName(BidEngine::heatLevel(hs));
        enriched.append(s);
    }

    return HttpResponse::ok(QJsonObject{
        {"shots",     enriched},
        {"count",     shots.size()},
        {"avg_bid",   BidEngine::round2(avgBid)},
        {"total_bid", BidEngine::round2(total)}
    });
}

// ── GET /api/v1/shots/:id ─────────────────────────────────────────────────────
HttpResponse RestServer::handleGetShot(const HttpRequest& req) {
    QString id = req.pathParams.value("id");
    if (id.isEmpty()) return HttpResponse::badRequest("Missing shot id");

    Shot s = m_db->getShotById(id);
    if (s.id.isEmpty()) return HttpResponse::notFound("Shot not found: " + id);

    return HttpResponse::ok(s.toJson());
}

// ── POST /api/v1/shots ────────────────────────────────────────────────────────
HttpResponse RestServer::handleCreateShot(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    if (body.isEmpty())
        return HttpResponse::badRequest("Request body is empty");

    if (!body.contains("shot_code") || !body.contains("bid"))
        return HttpResponse::badRequest("Required fields: shot_code, bid");

    Shot s = Shot::fromJson(body);
    s.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    s.createdAt = QDateTime::currentDateTimeUtc();
    s.updatedAt = s.createdAt;

    if (!m_db->insertShot(s))
        return HttpResponse::internalError("Failed to create shot");

    // Notify via WebSocket
    if (m_ws) m_ws->broadcastShotCreated(s);
    // Notify subscribers
    if (m_notif) m_notif->notifyShotCreated(s);

    return HttpResponse::created(s.toJson());
}

// ── PUT /api/v1/shots/:id ─────────────────────────────────────────────────────
HttpResponse RestServer::handleUpdateShot(const HttpRequest& req) {
    QString id = req.pathParams.value("id");
    QJsonObject body = req.bodyJson();
    if (id.isEmpty() || body.isEmpty())
        return HttpResponse::badRequest("Missing shot id or body");

    Shot existing = m_db->getShotById(id);
    if (existing.id.isEmpty())
        return HttpResponse::notFound("Shot not found: " + id);

    // Merge update
    Shot updated = Shot::fromJson(body);
    updated.id        = id;
    updated.updatedAt = QDateTime::currentDateTimeUtc();

    // ── VALIDATION: Hard constraint ───────────────────────────────────────────
    ValidationResult vr = BidEngine::validateBids(updated.bid, updated.assignedBids);
    if (!vr.valid) {
        // Notify over-allocation
        if (m_ws)    m_ws->broadcastOverAllocation(updated, vr.overAmount);
        if (m_notif) m_notif->notifyOverAllocation(updated, vr.overAmount);

        return HttpResponse::conflict(
            QString("Over-allocation: %1").arg(vr.message));
    }

    if (!m_db->updateShot(updated))
        return HttpResponse::internalError("Failed to update shot");

    if (m_ws)    m_ws->broadcastShotUpdated(updated);
    if (m_notif) m_notif->notifyBidUpdated(updated);

    return HttpResponse::ok(updated.toJson());
}

// ── DELETE /api/v1/shots/:id ──────────────────────────────────────────────────
HttpResponse RestServer::handleDeleteShot(const HttpRequest& req) {
    QString id = req.pathParams.value("id");
    if (id.isEmpty()) return HttpResponse::badRequest("Missing shot id");

    if (!m_db->deleteShot(id))
        return HttpResponse::internalError("Failed to delete shot");

    return HttpResponse::noContent();
}

// ── GET /api/v1/projects ──────────────────────────────────────────────────────
HttpResponse RestServer::handleGetProjects(const HttpRequest&) {
    QVector<Project> projects = m_db->getAllProjects();
    QJsonArray arr;
    for (const auto& p : projects) arr.append(p.toJson());
    return HttpResponse::ok(arr);
}

HttpResponse RestServer::handleCreateProject(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    Project p = Project::fromJson(body);
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!m_db->insertProject(p))
        return HttpResponse::internalError("Failed to create project");
    return HttpResponse::created(p.toJson());
}

// ── GET /api/v1/artists ───────────────────────────────────────────────────────
HttpResponse RestServer::handleGetArtists(const HttpRequest&) {
    QVector<Artist> artists = m_db->getAllArtists();
    QJsonArray arr;
    for (const auto& a : artists) arr.append(a.toJson());
    return HttpResponse::ok(arr);
}

// ── POST /api/v1/bids/validate ────────────────────────────────────────────────
// Body: { "shot_bid": 2.0, "artist_bids": [1.5, 0.5] }
HttpResponse RestServer::handleValidateBids(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    double shotBid = body["shot_bid"].toDouble();
    QJsonArray bidArr = body["artist_bids"].toArray();

    QVector<ArtistBid> bids;
    for (const auto& v : bidArr) {
        ArtistBid ab;
        if (v.isDouble())     ab.bid = v.toDouble();
        else if (v.isObject()) ab.bid = v.toObject()["bid"].toDouble();
        bids.append(ab);
    }

    ValidationResult vr = BidEngine::validateBids(shotBid, bids);
    return HttpResponse::ok(QJsonObject{
        {"valid",        vr.valid},
        {"message",      vr.message},
        {"shot_bid",     shotBid},
        {"assigned_sum", vr.assignedSum},
        {"over_amount",  vr.overAmount},
        {"remaining",    BidEngine::round2(shotBid - vr.assignedSum)},
        {"utilisation",  shotBid > 0 ? BidEngine::round2(vr.assignedSum / shotBid * 100.0) : 0.0}
    });
}

// ── POST /api/v1/bids/distribute ──────────────────────────────────────────────
// Body: { "shot_bid": 2.0, "artist_count": 2 }
HttpResponse RestServer::handleAutoDistribute(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    double shotBid   = body["shot_bid"].toDouble();
    int    count     = body["artist_count"].toInt();

    if (count <= 0 || shotBid <= 0)
        return HttpResponse::badRequest("shot_bid > 0 and artist_count > 0 required");

    QVector<double> bids = BidEngine::autoDistribute(shotBid, count);
    QJsonArray arr;
    for (double b : bids) arr.append(b);

    return HttpResponse::ok(QJsonObject{
        {"shot_bid",  shotBid},
        {"count",     count},
        {"each",      BidEngine::round2(shotBid / count)},
        {"bids",      arr},
        {"total",     BidEngine::round2(BidEngine::sumArtistBids(
                          QVector<ArtistBid>(count, ArtistBid{})
                          // just sum the arr:
                      ))}
    });
}

// ── POST /api/v1/bids/scale ───────────────────────────────────────────────────
// Body: { "new_shot_bid": 1.0, "old_bids": [1.5, 0.5] }
HttpResponse RestServer::handleScaleBids(const HttpRequest& req) {
    QJsonObject body   = req.bodyJson();
    double newShotBid  = body["new_shot_bid"].toDouble();
    QJsonArray oldArr  = body["old_bids"].toArray();

    QVector<double> oldBids;
    for (const auto& v : oldArr) oldBids.append(v.toDouble());

    if (newShotBid <= 0 || oldBids.isEmpty())
        return HttpResponse::badRequest("new_shot_bid > 0 and old_bids required");

    QVector<double> newBids = BidEngine::scaleBids(oldBids, newShotBid);
    QJsonArray newArr;
    for (double b : newBids) newArr.append(b);

    return HttpResponse::ok(QJsonObject{
        {"new_shot_bid", newShotBid},
        {"old_bids",     oldArr},
        {"new_bids",     newArr}
    });
}

// ── GET /api/v1/heatmap/:projectId ───────────────────────────────────────────
HttpResponse RestServer::handleGetHeatmap(const HttpRequest& req) {
    QString projectId = req.pathParams.value("projectId");
    QVector<Shot> shots = m_db->getAllShots(projectId);

    double avg = BidEngine::projectAverageBid(shots);
    QJsonArray heatData;

    for (const auto& s : shots) {
        double hs = BidEngine::calculateHeatScore(s.bid, avg);
        int    lv = BidEngine::heatLevel(hs);
        heatData.append(QJsonObject{
            {"shot_id",       s.id},
            {"shot_code",     s.code},
            {"bid",           s.bid},
            {"heat_score",    hs},
            {"heat_level",    lv},
            {"heat_label",    BidEngine::heatLevelName(lv)},
            {"assigned",      s.assignedTotal()},
            {"over",          s.isOverAllocated()}
        });
    }

    return HttpResponse::ok(QJsonObject{
        {"project_id",  projectId},
        {"avg_bid",     BidEngine::round2(avg)},
        {"shot_count",  shots.size()},
        {"heatmap",     heatData}
    });
}

// ── Auth ──────────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleLogin(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    QString username = body["username"].toString();
    QString password = body["password"].toString();

    // In production: verify against DB with bcrypt
    if (username.isEmpty() || password.isEmpty())
        return HttpResponse::badRequest("username and password required");

    // Demo: accept any non-empty credentials
    QString token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return HttpResponse::ok(QJsonObject{
        {"access_token",  token},
        {"token_type",    "Bearer"},
        {"expires_in",    3600},
        {"user",          QJsonObject{{"username", username}, {"role", "producer"}}}
    });
}

HttpResponse RestServer::handleRefreshToken(const HttpRequest& req) {
    QJsonObject body = req.bodyJson();
    QString refresh  = body["refresh_token"].toString();
    if (refresh.isEmpty())
        return HttpResponse::badRequest("refresh_token required");

    QString newToken = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return HttpResponse::ok(QJsonObject{
        {"access_token", newToken},
        {"token_type",   "Bearer"},
        {"expires_in",   3600}
    });
}

// ── License ───────────────────────────────────────────────────────────────────
HttpResponse RestServer::handleValidateLicense(const HttpRequest& req) {
    QString key = req.queryParams.value("key", req.headers.value("x-license-key",""));
    if (key.isEmpty())
        return HttpResponse::badRequest("License key required");

    // Demo validation
    bool valid = key.length() >= 16;
    return HttpResponse::ok(QJsonObject{
        {"valid",      valid},
        {"key",        key},
        {"plan",       valid ? "professional" : "none"},
        {"expires_at", valid ? "2026-12-31" : ""},
        {"features",   QJsonArray{"shots","finance","review","collaboration"}}
    });
}

} // namespace BB
