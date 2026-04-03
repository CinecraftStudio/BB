// src/frontend/controllers/bid_controller.cpp
#include "bid_controller.h"
#include <QDebug>
namespace BB {
BidController::BidController(DbManager* db, WebSocketClient* ws, QObject* p)
    : QObject(p), m_db(db), m_ws(ws) {}
void BidController::onShotSelected(const Shot& shot) { m_current = shot; }
void BidController::saveBids(const Shot& shot) {
    ValidationResult vr = BidEngine::validateBids(shot.bid, shot.assignedBids);
    if (!vr.valid) {
        emit overAllocationDetected(vr.overAmount);
        emit saveFailed(vr.message);
        return;
    }
    if (!m_db->updateShot(shot)) {
        emit saveFailed("Database update failed"); return;
    }
    m_current = shot;
    if (m_ws && m_ws->isConnected())
        m_ws->publishBidUpdate(shot, "local_user");
    emit savedSuccessfully(shot);
}
} // namespace BB
