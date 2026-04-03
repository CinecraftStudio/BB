// src/backend/server/websocket_server.h
#pragma once
#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QSet>
#include <QJsonObject>
#include "../../shared/database/db_manager.h"

namespace BB {
class WebSocketServer : public QObject {
    Q_OBJECT
public:
    explicit WebSocketServer(DbManager* db, QObject* parent = nullptr);
    bool start(const QString& host, quint16 port);
    void stop();
    void broadcastShotCreated(const Shot& s);
    void broadcastShotUpdated(const Shot& s);
    void broadcastBidUpdated(const Shot& s);
    void broadcastOverAllocation(const Shot& s, double amt);
    void broadcastNotification(const QString& msg);
    int  clientCount() const { return m_clients.size(); }
private slots:
    void onNewConnection();
    void onTextMessage(const QString& msg);
    void onClientDisconnected();
private:
    void broadcast(const QJsonObject& obj);
    QWebSocketServer* m_server = nullptr;
    DbManager*        m_db     = nullptr;
    QSet<QWebSocket*> m_clients;
};
} // namespace BB
