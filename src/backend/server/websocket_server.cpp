// src/backend/server/websocket_server.cpp
#include "websocket_server.h"
#include <QJsonDocument>
#include <QHostAddress>
#include <QDateTime>
#include <QDebug>

namespace BB {

WebSocketServer::WebSocketServer(DbManager* db, QObject* parent)
    : QObject(parent), m_db(db)
{
    m_server = new QWebSocketServer("BBStudio", QWebSocketServer::NonSecureMode, this);
    connect(m_server, &QWebSocketServer::newConnection, this, &WebSocketServer::onNewConnection);
}

bool WebSocketServer::start(const QString& host, quint16 port) {
    return m_server->listen(QHostAddress(host), port);
}
void WebSocketServer::stop() { m_server->close(); }

void WebSocketServer::onNewConnection() {
    QWebSocket* s = m_server->nextPendingConnection();
    connect(s, &QWebSocket::textMessageReceived, this, &WebSocketServer::onTextMessage);
    connect(s, &QWebSocket::disconnected,        this, &WebSocketServer::onClientDisconnected);
    m_clients.insert(s);
    qDebug() << "[WSServer] Client connected, total:" << m_clients.size();
    s->sendTextMessage(QJsonDocument(QJsonObject{
        {"type","connected"},{"clients",m_clients.size()},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}
    }).toJson(QJsonDocument::Compact));
}

void WebSocketServer::onTextMessage(const QString& msg) {
    QJsonObject obj = QJsonDocument::fromJson(msg.toUtf8()).object();
    QString type = obj["type"].toString();
    // Echo subscription acknowledgement
    if (type == "subscribe" || type == "auth" || type == "heartbeat") {
        auto* s = qobject_cast<QWebSocket*>(sender());
        if (s) s->sendTextMessage(QJsonDocument(QJsonObject{
            {"type","ack"},{"ref",type},
            {"timestamp",QDateTime::currentMSecsSinceEpoch()}
        }).toJson(QJsonDocument::Compact));
    }
}

void WebSocketServer::onClientDisconnected() {
    QWebSocket* s = qobject_cast<QWebSocket*>(sender());
    if (s) { m_clients.remove(s); s->deleteLater(); }
}

void WebSocketServer::broadcast(const QJsonObject& obj) {
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    for (QWebSocket* s : m_clients) s->sendTextMessage(data);
}

void WebSocketServer::broadcastShotCreated(const Shot& s) {
    broadcast(QJsonObject{{"type","shot_created"},{"payload",s.toJson()},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}});
}
void WebSocketServer::broadcastShotUpdated(const Shot& s) {
    broadcast(QJsonObject{{"type","shot_updated"},{"payload",s.toJson()},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}});
}
void WebSocketServer::broadcastBidUpdated(const Shot& s) {
    broadcast(QJsonObject{{"type","bid_updated"},
        {"shot_id",s.id},{"shot_code",s.code},
        {"assigned_total",s.assignedTotal()},{"remaining",s.remaining()},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}});
}
void WebSocketServer::broadcastOverAllocation(const Shot& s, double amt) {
    broadcast(QJsonObject{{"type","over_allocation"},
        {"shot_code",s.code},{"over_amount",amt},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}});
}
void WebSocketServer::broadcastNotification(const QString& msg) {
    broadcast(QJsonObject{{"type","notification"},{"message",msg},
        {"timestamp",QDateTime::currentMSecsSinceEpoch()}});
}

} // namespace BB
