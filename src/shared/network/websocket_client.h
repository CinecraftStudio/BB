// =============================================================================
// BLACKBOY Studio OS — WebSocket / gRPC Realtime Client
// File: src/shared/network/websocket_client.h
// =============================================================================
#pragma once

#include <QObject>
#include <QWebSocket>
#include <QTimer>
#include <QJsonObject>
#include <QJsonDocument>
#include "../models/shot_model.h"

namespace BB {

// ─── RealtimeEvent ────────────────────────────────────────────────────────────
struct RealtimeEvent {
    enum class Type {
        ShotCreated,
        ShotUpdated,
        BidUpdated,
        OverAllocation,
        ArtistAssigned,
        TaskAssigned,
        ReviewAdded,
        Notification,
        UserOnline,
        UserOffline,
        HeartBeat
    };

    Type        type;
    QString     shotId;
    QString     projectId;
    QString     userId;
    QString     message;
    QJsonObject payload;
    qint64      timestamp = 0;

    static RealtimeEvent fromJson(const QJsonObject& obj);
    QJsonObject toJson() const;
};

// ─── WebSocketClient ──────────────────────────────────────────────────────────
class WebSocketClient : public QObject {
    Q_OBJECT

public:
    explicit WebSocketClient(QObject* parent = nullptr);
    ~WebSocketClient();

    void connectToServer(const QString& url = "ws://localhost:8080/ws");
    void disconnect();
    bool isConnected() const;

    // ── Publish ──────────────────────────────────────────────────────────────
    void publishShotUpdate(const Shot& shot);
    void publishBidUpdate(const Shot& shot, const QString& userId);
    void publishOverAllocation(const Shot& shot, double overAmount);
    void publishNotification(const QString& message, const QStringList& recipients);

    // ── Subscribe ────────────────────────────────────────────────────────────
    void subscribeToProject(const QString& projectId);
    void subscribeToShot(const QString& shotId);

    QString serverUrl() const { return m_url; }
    void setAuthToken(const QString& token) { m_authToken = token; }

signals:
    void connected();
    void disconnected();
    void eventReceived(const RealtimeEvent& event);
    void shotUpdatedRemotely(const Shot& shot);
    void bidUpdatedRemotely(const QString& shotId, double newBid);
    void overAllocationAlert(const QString& shotCode, double amount);
    void notificationReceived(const QString& msg);
    void connectionError(const QString& err);

private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString& message);
    void onError(QAbstractSocket::SocketError err);
    void onHeartbeatTimer();
    void onReconnectTimer();

private:
    void sendJson(const QJsonObject& obj);
    void processEvent(const RealtimeEvent& ev);
    void scheduleReconnect();

    QWebSocket* m_socket        = nullptr;
    QTimer*     m_heartbeat     = nullptr;
    QTimer*     m_reconnect     = nullptr;
    QString     m_url;
    QString     m_authToken;
    QStringList m_subscriptions;
    bool        m_intentionalDisc = false;
    int         m_reconnectDelay  = 2000; // ms
};

} // namespace BB
