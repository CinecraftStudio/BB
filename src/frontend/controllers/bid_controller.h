// src/frontend/controllers/bid_controller.h
#pragma once
#include <QObject>
#include "../../shared/database/db_manager.h"
#include "../../shared/network/websocket_client.h"
#include "../../shared/models/bid_engine.h"
namespace BB {
class BidController : public QObject {
    Q_OBJECT
public:
    explicit BidController(DbManager* db, WebSocketClient* ws, QObject* p=nullptr);
public slots:
    void onShotSelected(const Shot& shot);
    void saveBids(const Shot& shot);
signals:
    void savedSuccessfully(const Shot& shot);
    void overAllocationDetected(double amount);
    void saveFailed(const QString& msg);
private:
    DbManager*       m_db;
    WebSocketClient* m_ws;
    Shot             m_current;
};
} // namespace BB
