// =============================================================================
// BLACKBOY Studio OS — HTTP REST Server
// File: src/backend/server/http_server.h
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

namespace BB {

class WebSocketServer;

// ─── HttpRequest ──────────────────────────────────────────────────────────────
struct HttpRequest {
    QString              method;
    QString              path;
    QHash<QString,QString> headers;
    QHash<QString,QString> queryParams;
    QByteArray           body;
    QJsonObject          json() const;
    QString              pathSegment(int idx) const;
    QString              bearer() const;  // Authorization: Bearer <token>
};

// ─── HttpResponse ─────────────────────────────────────────────────────────────
struct HttpResponse {
    int                  statusCode = 200;
    QHash<QString,QString> headers;
    QByteArray           body;

    static HttpResponse ok(const QJsonObject& obj);
    static HttpResponse ok(const QJsonArray& arr);
    static HttpResponse created(const QJsonObject& obj);
    static HttpResponse noContent();
    static HttpResponse badRequest(const QString& msg);
    static HttpResponse notFound(const QString& msg = "Not found");
    static HttpResponse unauthorized(const QString& msg = "Unauthorized");
    static HttpResponse internalError(const QString& msg);

    QByteArray toRaw() const;
};

// ─── Route handler type ───────────────────────────────────────────────────────
using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

// ─── HttpServer ───────────────────────────────────────────────────────────────
class HttpServer : public QObject {
    Q_OBJECT

public:
    explicit HttpServer(DbManager* db, QObject* parent = nullptr);

    bool start(const QString& host = "0.0.0.0", quint16 port = 8080);
    void stop();
    void setWebSocketServer(WebSocketServer* ws) { m_ws = ws; }

    // Route registration
    void GET   (const QString& pattern, RouteHandler h);
    void POST  (const QString& pattern, RouteHandler h);
    void PUT   (const QString& pattern, RouteHandler h);
    void PATCH (const QString& pattern, RouteHandler h);
    void DELETE(const QString& pattern, RouteHandler h);

private slots:
    void onNewConnection();
    void onClientReadyRead();
    void onClientDisconnected();

private:
    void registerRoutes();
    HttpRequest  parseRequest(const QByteArray& raw);
    HttpResponse dispatch(const HttpRequest& req);
    bool matchRoute(const QString& pattern, const QString& path,
                    QHash<QString,QString>& params) const;
    void sendResponse(QTcpSocket* sock, const HttpResponse& res);

    // ── Route handlers (declared, defined in handlers/) ───────────────────────
    HttpResponse handleGetShots      (const HttpRequest& req);
    HttpResponse handleGetShot       (const HttpRequest& req);
    HttpResponse handleCreateShot    (const HttpRequest& req);
    HttpResponse handleUpdateShot    (const HttpRequest& req);
    HttpResponse handleDeleteShot    (const HttpRequest& req);
    HttpResponse handleUpdateBids    (const HttpRequest& req);
    HttpResponse handleAutoDistribute(const HttpRequest& req);
    HttpResponse handleScaleBids     (const HttpRequest& req);
    HttpResponse handleValidateBids  (const HttpRequest& req);
    HttpResponse handleHeatmap       (const HttpRequest& req);
    HttpResponse handleGetProjects   (const HttpRequest& req);
    HttpResponse handleCreateProject (const HttpRequest& req);
    HttpResponse handleGetArtists    (const HttpRequest& req);
    HttpResponse handleHealth        (const HttpRequest& req);

    struct Route {
        QString      method;
        QString      pattern;
        RouteHandler handler;
    };

    QTcpServer*      m_server   = nullptr;
    DbManager*       m_db       = nullptr;
    WebSocketServer* m_ws       = nullptr;
    QVector<Route>   m_routes;
    QHash<QTcpSocket*, QByteArray> m_buffers;
};

} // namespace BB
