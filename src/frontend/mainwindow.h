// =============================================================================
// BLACKBOY Studio OS — Main Window
// File: src/frontend/mainwindow.h
// =============================================================================
#pragma once

#include <QMainWindow>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QLabel>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QMenu>
#include <memory>

#include "../shared/database/db_manager.h"
#include "../shared/network/websocket_client.h"
#include "../shared/models/bid_engine.h"

// Forward declarations
namespace BB {
    class ShotTableWidget;
    class BidPanelWidget;
    class StatsBarWidget;
    class HeatmapWidget;
    class NotificationPanel;
    class ShotController;
    class BidController;
}

namespace BB {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(bool offlineMode = false,
                        const QString& dbUri = "mongodb://localhost:27017",
                        QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    // ── Database ─────────────────────────────────────────────────────────────
    void onDbConnected();
    void onDbError(const QString& msg);
    void onShotCreated(const Shot& shot);
    void onBidUpdated(const Shot& shot);
    void onOverAllocation(const Shot& shot, double amount);

    // ── Navigation ───────────────────────────────────────────────────────────
    void showShotsPage();
    void showSequencesPage();
    void showReviewPage();
    void showFinancePage();
    void showAdminPage();

    // ── Actions ──────────────────────────────────────────────────────────────
    void onNewShot();
    void onNewProject();
    void onSaveSelected();
    void onExportReport();
    void onOpenSettings();
    void onCheckForUpdates();

    // ── Realtime ─────────────────────────────────────────────────────────────
    void onWsConnected();
    void onWsDisconnected();
    void onWsEvent(const RealtimeEvent& ev);
    void onRemoteOverAllocation(const QString& shotCode, double amount);

    // ── Status ───────────────────────────────────────────────────────────────
    void updateConnectionStatus();
    void onStatusTimer();

private:
    void setupUI();
    void setupTopBar();
    void setupStatsBar();
    void setupMainArea();
    void setupStatusBar();
    void setupMenuBar();
    void setupToolBar();
    void setupTrayIcon();
    void setupConnections();

    void connectDatabase();
    void connectWebSocket();
    void refreshAllData();
    void showNotification(const QString& title, const QString& msg);
    void showOverAllocationAlert(const QString& shotCode, double amount);

    // ── UI Components ────────────────────────────────────────────────────────
    QWidget*         m_topBar        = nullptr;
    QWidget*         m_statsBar      = nullptr;
    QSplitter*       m_mainSplitter  = nullptr;
    QStackedWidget*  m_pageStack     = nullptr;

    // Shots page
    ShotTableWidget*    m_shotTable   = nullptr;
    BidPanelWidget*     m_bidPanel    = nullptr;
    StatsBarWidget*     m_statsWidget = nullptr;
    HeatmapWidget*      m_heatmap     = nullptr;
    NotificationPanel*  m_notifPanel  = nullptr;

    // Status bar
    QLabel*  m_dbStatusLabel  = nullptr;
    QLabel*  m_wsStatusLabel  = nullptr;
    QLabel*  m_modeLabel      = nullptr;
    QLabel*  m_clockLabel     = nullptr;
    QTimer*  m_statusTimer    = nullptr;

    // System tray
    QSystemTrayIcon* m_trayIcon = nullptr;
    QMenu*           m_trayMenu = nullptr;

    // Navigation buttons
    QWidget* m_navBar = nullptr;

    // ── Backend ──────────────────────────────────────────────────────────────
    std::unique_ptr<DbManager>       m_db;
    std::unique_ptr<WebSocketClient> m_ws;
    std::unique_ptr<BidEngine>       m_bidEngine;
    std::unique_ptr<ShotController>  m_shotCtrl;
    std::unique_ptr<BidController>   m_bidCtrl;

    // ── State ────────────────────────────────────────────────────────────────
    bool    m_offlineMode   = false;
    QString m_dbUri;
    QString m_currentProjectId = "proj_001";
    int     m_notifCount    = 0;
};

} // namespace BB
