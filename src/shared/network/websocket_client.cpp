// =============================================================================
// BLACKBOY Studio OS — WebSocket Client Implementation
// File: src/shared/network/websocket_client.cpp
// =============================================================================
#include "websocket_client.h"
#include <QJsonArray>
#include <QDateTime>
#include <QDebug>

namespace BB {

// ─── RealtimeEvent ────────────────────────────────────────────────────────────
RealtimeEvent RealtimeEvent::fromJson(const QJsonObject& obj) {
    RealtimeEvent ev;
    const QString t = obj["type"].toString();
    if      (t == "shot_created")    ev.type = Type::ShotCreated;
    else if (t == "shot_updated")    ev.type = Type::ShotUpdated;
    else if (t == "bid_updated")     ev.type = Type::BidUpdated;
    else if (t == "over_allocation") ev.type = Type::OverAllocation;
    else if (t == "artist_assigned") ev.type = Type::ArtistAssigned;
    else if (t == "task_assigned")   ev.type = Type::TaskAssigned;
    else if (t == "review_added")    ev.type = Type::ReviewAdded;
    else if (t == "notification")    ev.type = Type::Notification;
    else if (t == "user_online")     ev.type = Type::UserOnline;
    else if (t == "user_offline")    ev.type = Type::UserOffline;
    else                             ev.type = Type::HeartBeat;

    ev.shotId    = obj["shot_id"].toString();
    ev.projectId = obj["project_id"].toString();
    ev.userId    = obj["user_id"].toString();
    ev.message   = obj["message"].toString();
    ev.payload   = obj["payload"].toObject();
    ev.timestamp = obj["timestamp"].toVariant().toLongLong();
    return ev;
}

QJsonObject RealtimeEvent::toJson() const {
    static const QStringList names = {
        "shot_created","shot_updated","bid_updated","over_allocation",
        "artist_assigned","task_assigned","review_added","notification",
        "user_online","user_offline","heartbeat"
    };
    return QJsonObject{
        {"type",       names[static_cast<int>(type)]},
        {"shot_id",    shotId},
        {"project_id", projectId},
        {"user_id",    userId},
        {"message",    message},
        {"payload",    payload},
        {"timestamp",  QDateTime::currentMSecsSinceEpoch()}
    };
}

// ─── WebSocketClient ──────────────────────────────────────────────────────────
WebSocketClient::WebSocketClient(QObject* parent) : QObject(parent) {
    m_socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);

    connect(m_socket, &QWebSocket::connected,
            this,     &WebSocketClient::onConnected);
    connect(m_socket, &QWebSocket::disconnected,
            this,     &WebSocketClient::onDisconnected);
    connect(m_socket, &QWebSocket::textMessageReceived,
            this,     &WebSocketClient::onTextMessageReceived);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this,     &WebSocketClient::onError);

    // Heartbeat every 30 seconds
    m_heartbeat = new QTimer(this);
    m_heartbeat->setInterval(30000);
    connect(m_heartbeat, &QTimer::timeout, this, &WebSocketClient::onHeartbeatTimer);

    // Reconnect timer
    m_reconnect = new QTimer(this);
    m_reconnect->setSingleShot(true);
    connect(m_reconnect, &QTimer::timeout, this, &WebSocketClient::onReconnectTimer);
}

WebSocketClient::~WebSocketClient() {
    m_intentionalDisc = true;
    disconnect();
}

void WebSocketClient::connectToServer(const QString& url) {
    m_url = url;
    m_intentionalDisc = false;
    qDebug() << "[WS] Connecting to" << m_url;
    m_socket->open(QUrl(m_url));
}

void WebSocketClient::disconnect() {
    m_heartbeat->stop();
    m_reconnect->stop();
    m_socket->close();
}

bool WebSocketClient::isConnected() const {
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

// ─── Slots ────────────────────────────────────────────────────────────────────
void WebSocketClient::onConnected() {
    qDebug() << "[WS] Connected to" << m_url;
    m_reconnectDelay = 2000;
    m_heartbeat->start();

    // Authenticate
    if (!m_authToken.isEmpty()) {
        sendJson({{"type", "auth"}, {"token", m_authToken}});
    }

    // Re-subscribe
    for (const auto& sub : m_subscriptions) {
        sendJson({{"type", "subscribe"}, {"channel", sub}});
    }

    emit connected();
}

void WebSocketClient::onDisconnected() {
    qDebug() << "[WS] Disconnected";
    m_heartbeat->stop();
    emit disconnected();

    if (!m_intentionalDisc) {
        scheduleReconnect();
    }
}

void WebSocketClient::onTextMessageReceived(const QString& message) {
    QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) return;

    RealtimeEvent ev = RealtimeEvent::fromJson(doc.object());
    processEvent(ev);
    emit eventReceived(ev);
}

void WebSocketClient::onError(QAbstractSocket::SocketError err) {
    Q_UNUSED(err)
    QString msg = m_socket->errorString();
    qWarning() << "[WS] Error:" << msg;
    emit connectionError(msg);
}

void WebSocketClient::onHeartbeatTimer() {
    if (isConnected()) {
        sendJson({{"type", "heartbeat"},
                  {"timestamp", QDateTime::currentMSecsSinceEpoch()}});
    }
}

void WebSocketClient::onReconnectTimer() {
    qDebug() << "[WS] Attempting reconnect...";
    m_socket->open(QUrl(m_url));
}

// ─── Publish ──────────────────────────────────────────────────────────────────
void WebSocketClient::publishShotUpdate(const Shot& shot) {
    RealtimeEvent ev;
    ev.type    = RealtimeEvent::Type::ShotUpdated;
    ev.shotId  = shot.id;
    ev.payload = shot.toJson();
    sendJson(ev.toJson());
}

void WebSocketClient::publishBidUpdate(const Shot& shot, const QString& userId) {
    RealtimeEvent ev;
    ev.type    = RealtimeEvent::Type::BidUpdated;
    ev.shotId  = shot.id;
    ev.userId  = userId;
    ev.message = QString("Bid updated for %1").arg(shot.code);
    ev.payload = QJsonObject{
        {"shot_code",      shot.code},
        {"shot_bid",       shot.bid},
        {"assigned_total", shot.assignedTotal()},
        {"remaining",      shot.remaining()}
    };
    sendJson(ev.toJson());
}

void WebSocketClient::publishOverAllocation(const Shot& shot, double overAmount) {
    RealtimeEvent ev;
    ev.type    = RealtimeEvent::Type::OverAllocation;
    ev.shotId  = shot.id;
    ev.message = QString("OVER-ALLOCATION on %1: +$%2K").arg(shot.code).arg(overAmount, 0, 'f', 2);
    ev.payload = QJsonObject{
        {"shot_code",  shot.code},
        {"shot_bid",   shot.bid},
        {"assigned",   shot.assignedTotal()},
        {"over_amount",overAmount}
    };
    sendJson(ev.toJson());
}

void WebSocketClient::publishNotification(const QString& message,
                                          const QStringList& recipients)
{
    QJsonArray rec;
    for (const auto& r : recipients) rec.append(r);
    sendJson(QJsonObject{
        {"type",       "notification"},
        {"message",    message},
        {"recipients", rec},
        {"timestamp",  QDateTime::currentMSecsSinceEpoch()}
    });
}

void WebSocketClient::subscribeToProject(const QString& projectId) {
    QString channel = "project:" + projectId;
    if (!m_subscriptions.contains(channel))
        m_subscriptions.append(channel);
    if (isConnected())
        sendJson({{"type", "subscribe"}, {"channel", channel}});
}

void WebSocketClient::subscribeToShot(const QString& shotId) {
    QString channel = "shot:" + shotId;
    if (!m_subscriptions.contains(channel))
        m_subscriptions.append(channel);
    if (isConnected())
        sendJson({{"type", "subscribe"}, {"channel", channel}});
}

// ─── Internal ─────────────────────────────────────────────────────────────────
void WebSocketClient::sendJson(const QJsonObject& obj) {
    if (!isConnected()) return;
    m_socket->sendTextMessage(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

void WebSocketClient::processEvent(const RealtimeEvent& ev) {
    switch (ev.type) {
    case RealtimeEvent::Type::ShotUpdated:
    case RealtimeEvent::Type::BidUpdated: {
        Shot s = Shot::fromJson(ev.payload);
        emit shotUpdatedRemotely(s);
        emit bidUpdatedRemotely(ev.shotId, s.assignedTotal());
        break;
    }
    case RealtimeEvent::Type::OverAllocation:
        emit overAllocationAlert(ev.payload["shot_code"].toString(),
                                 ev.payload["over_amount"].toDouble());
        break;
    case RealtimeEvent::Type::Notification:
        emit notificationReceived(ev.message);
        break;
    default:
        break;
    }
}

void WebSocketClient::scheduleReconnect() {
    qDebug() << "[WS] Reconnect in" << m_reconnectDelay << "ms";
    m_reconnect->start(m_reconnectDelay);
    m_reconnectDelay = std::min(m_reconnectDelay * 2, 30000); // exponential backoff
}

} // namespace BB
