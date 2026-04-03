// src/backend/server/http_server.cpp
#include "http_server.h"
#include "websocket_server.h"
#include "../../shared/models/bid_engine.h"
#include <QTcpSocket>
#include <QJsonArray>
#include <QUrlQuery>
#include <QDebug>

namespace BB {

// ── HttpRequest helpers ───────────────────────────────────────────────────────
QJsonObject HttpRequest::json() const {
    return QJsonDocument::fromJson(body).object();
}
QString HttpRequest::pathSegment(int idx) const {
    auto parts = path.split('/', Qt::SkipEmptyParts);
    return (idx < parts.size()) ? parts[idx] : QString();
}
QString HttpRequest::bearer() const {
    QString auth = headers.value("authorization");
    if (auth.startsWith("Bearer ", Qt::CaseInsensitive))
        return auth.mid(7).trimmed();
    return {};
}

// ── HttpResponse helpers ──────────────────────────────────────────────────────
static HttpResponse jsonResponse(int code, const QJsonValue& val) {
    HttpResponse r;
    r.statusCode = code;
    r.headers["Content-Type"] = "application/json";
    r.headers["Access-Control-Allow-Origin"] = "*";
    QJsonDocument doc;
    if (val.isObject()) doc = QJsonDocument(val.toObject());
    else if (val.isArray()) doc = QJsonDocument(val.toArray());
    r.body = doc.toJson(QJsonDocument::Compact);
    return r;
}
HttpResponse HttpResponse::ok(const QJsonObject& o)   { return jsonResponse(200, o); }
HttpResponse HttpResponse::ok(const QJsonArray& a)    { return jsonResponse(200, a); }
HttpResponse HttpResponse::created(const QJsonObject& o){ return jsonResponse(201, o); }
HttpResponse HttpResponse::noContent()                 { HttpResponse r; r.statusCode=204; r.headers["Access-Control-Allow-Origin"]="*"; return r; }
HttpResponse HttpResponse::badRequest(const QString& m){ return jsonResponse(400, QJsonObject{{"error",m}}); }
HttpResponse HttpResponse::notFound(const QString& m)  { return jsonResponse(404, QJsonObject{{"error",m}}); }
HttpResponse HttpResponse::unauthorized(const QString& m){ return jsonResponse(401, QJsonObject{{"error",m}}); }
HttpResponse HttpResponse::internalError(const QString& m){ return jsonResponse(500, QJsonObject{{"error",m}}); }

QByteArray HttpResponse::toRaw() const {
    static const QHash<int,QString> phrases{
        {200,"OK"},{201,"Created"},{204,"No Content"},
        {400,"Bad Request"},{401,"Unauthorized"},
        {404,"Not Found"},{500,"Internal Server Error"}
    };
    QString phrase = phrases.value(statusCode,"OK");
    QByteArray raw;
    raw += QString("HTTP/1.1 %1 %2\r\n").arg(statusCode).arg(phrase).toUtf8();
    raw += QString("Content-Length: %1\r\n").arg(body.size()).toUtf8();
    for (auto it = headers.cbegin(); it != headers.cend(); ++it)
        raw += (it.key() + ": " + it.value() + "\r\n").toUtf8();
    raw += "\r\n";
    raw += body;
    return raw;
}

// ── HttpServer ────────────────────────────────────────────────────────────────
HttpServer::HttpServer(DbManager* db, QObject* parent)
    : QObject(parent), m_db(db)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &HttpServer::onNewConnection);
    registerRoutes();
}

bool HttpServer::start(const QString& host, quint16 port) {
    return m_server->listen(QHostAddress(host), port);
}
void HttpServer::stop() { m_server->close(); }

void HttpServer::GET(const QString& p, RouteHandler h)    { m_routes.append({"GET",p,h}); }
void HttpServer::POST(const QString& p, RouteHandler h)   { m_routes.append({"POST",p,h}); }
void HttpServer::PUT(const QString& p, RouteHandler h)    { m_routes.append({"PUT",p,h}); }
void HttpServer::PATCH(const QString& p, RouteHandler h)  { m_routes.append({"PATCH",p,h}); }
void HttpServer::DELETE(const QString& p, RouteHandler h) { m_routes.append({"DELETE",p,h}); }

void HttpServer::registerRoutes() {
    // Health
    GET("/health", [this](const HttpRequest& r){ return handleHealth(r); });
    // Shots
    GET   ("/api/shots",          [this](const HttpRequest& r){ return handleGetShots(r); });
    GET   ("/api/shots/:id",      [this](const HttpRequest& r){ return handleGetShot(r); });
    POST  ("/api/shots",          [this](const HttpRequest& r){ return handleCreateShot(r); });
    PUT   ("/api/shots/:id",      [this](const HttpRequest& r){ return handleUpdateShot(r); });
    DELETE("/api/shots/:id",      [this](const HttpRequest& r){ return handleDeleteShot(r); });
    // Bids
    PATCH ("/api/shots/:id/bids", [this](const HttpRequest& r){ return handleUpdateBids(r); });
    POST  ("/api/shots/:id/bids/auto-distribute",  [this](const HttpRequest& r){ return handleAutoDistribute(r); });
    POST  ("/api/shots/:id/bids/scale",            [this](const HttpRequest& r){ return handleScaleBids(r); });
    POST  ("/api/shots/:id/bids/validate",         [this](const HttpRequest& r){ return handleValidateBids(r); });
    // Heatmap
    GET   ("/api/projects/:id/heatmap", [this](const HttpRequest& r){ return handleHeatmap(r); });
    // Projects
    GET   ("/api/projects",       [this](const HttpRequest& r){ return handleGetProjects(r); });
    POST  ("/api/projects",       [this](const HttpRequest& r){ return handleCreateProject(r); });
    // Artists
    GET   ("/api/artists",        [this](const HttpRequest& r){ return handleGetArtists(r); });
}

void HttpServer::onNewConnection() {
    while (m_server->hasPendingConnections()) {
        QTcpSocket* s = m_server->nextPendingConnection();
        connect(s, &QTcpSocket::readyRead,    this, &HttpServer::onClientReadyRead);
        connect(s, &QTcpSocket::disconnected, this, &HttpServer::onClientDisconnected);
        m_buffers[s] = QByteArray();
    }
}

void HttpServer::onClientReadyRead() {
    auto* s = qobject_cast<QTcpSocket*>(sender());
    if (!s) return;
    m_buffers[s] += s->readAll();
    // Simple: process when we have a full HTTP message
    QByteArray& buf = m_buffers[s];
    if (!buf.contains("\r\n\r\n")) return;
    HttpRequest req = parseRequest(buf);
    buf.clear();
    HttpResponse res = dispatch(req);
    sendResponse(s, res);
}

void HttpServer::onClientDisconnected() {
    auto* s = qobject_cast<QTcpSocket*>(sender());
    if (s) { m_buffers.remove(s); s->deleteLater(); }
}

HttpRequest HttpServer::parseRequest(const QByteArray& raw) {
    HttpRequest req;
    QList<QByteArray> lines = raw.split('\n');
    if (lines.isEmpty()) return req;

    // Request line
    QList<QByteArray> rl = lines[0].trimmed().split(' ');
    if (rl.size() >= 2) {
        req.method = QString(rl[0]).toUpper();
        QString fullPath = QString(rl[1]);
        int q = fullPath.indexOf('?');
        if (q >= 0) {
            req.path = fullPath.left(q);
            QUrlQuery uq(fullPath.mid(q+1));
            for (auto& p : uq.queryItems())
                req.queryParams[p.first] = p.second;
        } else {
            req.path = fullPath;
        }
    }
    // Headers
    int i = 1;
    for (; i < lines.size(); ++i) {
        QByteArray l = lines[i].trimmed();
        if (l.isEmpty()) break;
        int col = l.indexOf(':');
        if (col > 0)
            req.headers[QString(l.left(col)).toLower().trimmed()] =
                QString(l.mid(col+1)).trimmed();
    }
    // Body
    QByteArray body;
    for (int j = i+1; j < lines.size(); ++j) body += lines[j];
    req.body = body.trimmed();
    return req;
}

HttpResponse HttpServer::dispatch(const HttpRequest& req) {
    // OPTIONS (CORS preflight)
    if (req.method == "OPTIONS") {
        HttpResponse r; r.statusCode = 204;
        r.headers["Access-Control-Allow-Origin"]  = "*";
        r.headers["Access-Control-Allow-Methods"] = "GET,POST,PUT,PATCH,DELETE,OPTIONS";
        r.headers["Access-Control-Allow-Headers"] = "Content-Type,Authorization";
        return r;
    }
    QHash<QString,QString> params;
    for (const auto& route : m_routes) {
        if (route.method == req.method && matchRoute(route.pattern, req.path, params)) {
            return route.handler(req);
        }
    }
    return HttpResponse::notFound("Route not found: " + req.method + " " + req.path);
}

bool HttpServer::matchRoute(const QString& pattern, const QString& path,
                             QHash<QString,QString>& params) const {
    auto pp = pattern.split('/', Qt::SkipEmptyParts);
    auto rp = path.split('/', Qt::SkipEmptyParts);
    if (pp.size() != rp.size()) return false;
    for (int i = 0; i < pp.size(); ++i) {
        if (pp[i].startsWith(':')) params[pp[i].mid(1)] = rp[i];
        else if (pp[i] != rp[i]) return false;
    }
    return true;
}

void HttpServer::sendResponse(QTcpSocket* s, const HttpResponse& res) {
    s->write(res.toRaw());
    s->flush();
    s->disconnectFromHost();
}

// ── Route handlers ────────────────────────────────────────────────────────────
HttpResponse HttpServer::handleHealth(const HttpRequest&) {
    return HttpResponse::ok(QJsonObject{
        {"status","ok"},{"version","1.0.0"},
        {"db", m_db->isConnected() ? "connected" : "offline"},
        {"mode", m_db->currentMode() == DbManager::Mode::MongoDB ? "mongodb" : "sqlite"}
    });
}

HttpResponse HttpServer::handleGetShots(const HttpRequest& req) {
    QString projectId = req.queryParams.value("project_id","proj_001");
    auto shots = m_db->getAllShots(projectId);
    QJsonArray arr;
    for (const auto& s : shots) arr.append(s.toJson());
    return HttpResponse::ok(arr);
}

HttpResponse HttpServer::handleGetShot(const HttpRequest& req) {
    QString id = req.queryParams.value("id");
    if (id.isEmpty()) return HttpResponse::badRequest("Missing id");
    Shot s = m_db->getShotById(id);
    if (s.id.isEmpty()) return HttpResponse::notFound("Shot not found");
    return HttpResponse::ok(s.toJson());
}

HttpResponse HttpServer::handleCreateShot(const HttpRequest& req) {
    Shot s = Shot::fromJson(req.json());
    if (s.code.isEmpty()) return HttpResponse::badRequest("shot_code required");
    if (!m_db->insertShot(s)) return HttpResponse::internalError("Insert failed");
    if (m_ws) m_ws->broadcastShotCreated(s);
    return HttpResponse::created(s.toJson());
}

HttpResponse HttpServer::handleUpdateShot(const HttpRequest& req) {
    Shot s = Shot::fromJson(req.json());
    if (!m_db->updateShot(s)) return HttpResponse::internalError("Update failed");
    if (m_ws) m_ws->broadcastShotUpdated(s);
    return HttpResponse::ok(s.toJson());
}

HttpResponse HttpServer::handleDeleteShot(const HttpRequest& req) {
    QString id = req.queryParams.value("id");
    if (!m_db->deleteShot(id)) return HttpResponse::notFound();
    return HttpResponse::noContent();
}

HttpResponse HttpServer::handleUpdateBids(const HttpRequest& req) {
    QJsonObject body = req.json();
    Shot s = m_db->getShotById(body["shot_id"].toString());
    if (s.id.isEmpty()) return HttpResponse::notFound("Shot not found");
    s = Shot::fromJson(body);
    ValidationResult vr = BidEngine::validateBids(s.bid, s.assignedBids);
    if (!vr.valid) return HttpResponse::badRequest(vr.message);
    m_db->updateShot(s);
    if (m_ws) m_ws->broadcastBidUpdated(s);
    return HttpResponse::ok(s.toJson());
}

HttpResponse HttpServer::handleAutoDistribute(const HttpRequest& req) {
    QJsonObject body = req.json();
    double shotBid = body["shot_bid"].toDouble();
    int    count   = body["artist_count"].toInt();
    if (count <= 0) return HttpResponse::badRequest("artist_count must be > 0");
    auto vals = BidEngine::autoDistribute(shotBid, count);
    QJsonArray arr;
    for (double v : vals) arr.append(v);
    return HttpResponse::ok(QJsonObject{{"bids", arr},{"total", shotBid}});
}

HttpResponse HttpServer::handleScaleBids(const HttpRequest& req) {
    QJsonObject body = req.json();
    double newShotBid = body["new_shot_bid"].toDouble();
    QJsonArray oldArr  = body["old_bids"].toArray();
    QVector<double> old;
    for (auto v : oldArr) old.append(v.toDouble());
    auto scaled = BidEngine::scaleBids(old, newShotBid);
    QJsonArray arr;
    for (double v : scaled) arr.append(v);
    return HttpResponse::ok(QJsonObject{{"scaled_bids", arr},{"total", newShotBid}});
}

HttpResponse HttpServer::handleValidateBids(const HttpRequest& req) {
    QJsonObject body = req.json();
    double shotBid = body["shot_bid"].toDouble();
    QJsonArray bidsArr = body["artist_bids"].toArray();
    QVector<ArtistBid> bids;
    for (auto v : bidsArr) bids.append(ArtistBid::fromJson(v.toObject()));
    ValidationResult vr = BidEngine::validateBids(shotBid, bids);
    return HttpResponse::ok(QJsonObject{
        {"valid",        vr.valid},
        {"message",      vr.message},
        {"assigned_sum", vr.assignedSum},
        {"shot_bid",     vr.shotBid},
        {"over_amount",  vr.overAmount}
    });
}

HttpResponse HttpServer::handleHeatmap(const HttpRequest& req) {
    QString pid = req.queryParams.value("id","proj_001");
    auto shots = m_db->getAllShots(pid);
    double avg = BidEngine::projectAverageBid(shots);
    QJsonArray arr;
    for (auto& s : shots) {
        double hs  = BidEngine::calculateHeatScore(s.bid, avg);
        int    lv  = BidEngine::heatLevel(hs);
        arr.append(QJsonObject{
            {"shot_code",  s.code},
            {"bid",        s.bid},
            {"heat_score", hs},
            {"heat_level", lv},
            {"heat_name",  BidEngine::heatLevelName(lv)}
        });
    }
    return HttpResponse::ok(QJsonObject{
        {"project_id",  pid},
        {"average_bid", avg},
        {"shots",       arr}
    });
}

HttpResponse HttpServer::handleGetProjects(const HttpRequest&) {
    auto projects = m_db->getAllProjects();
    QJsonArray arr;
    for (const auto& p : projects) arr.append(p.toJson());
    return HttpResponse::ok(arr);
}

HttpResponse HttpServer::handleCreateProject(const HttpRequest& req) {
    Project p = Project::fromJson(req.json());
    m_db->insertProject(p);
    return HttpResponse::created(p.toJson());
}

HttpResponse HttpServer::handleGetArtists(const HttpRequest&) {
    auto artists = m_db->getAllArtists();
    QJsonArray arr;
    for (const auto& a : artists) arr.append(a.toJson());
    return HttpResponse::ok(arr);
}

} // namespace BB
