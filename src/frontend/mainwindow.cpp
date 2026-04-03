// =============================================================================
// BLACKBOY Studio OS — Main Window Implementation
// File: src/frontend/mainwindow.cpp
// =============================================================================
#include "mainwindow.h"
#include "widgets/shot_table_widget.h"
#include "widgets/bid_panel_widget.h"
#include "widgets/stats_bar_widget.h"
#include "widgets/heatmap_widget.h"
#include "widgets/notification_panel.h"
#include "controllers/shot_controller.h"
#include "controllers/bid_controller.h"
#include "dialogs/settings_dialog.h"
#include "dialogs/add_shot_dialog.h"
#include "dialogs/project_dialog.h"
#include "style/theme_manager.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QKeyEvent>
#include <QDateTime>
#include <QMessageBox>
#include <QFileDialog>
#include <QMenuBar>
#include <QToolBar>
#include <QAction>
#include <QApplication>
#include <QScreen>
#include <QDebug>

namespace BB {

// ─── Constructor ──────────────────────────────────────────────────────────────
MainWindow::MainWindow(bool offlineMode, const QString& dbUri, QWidget* parent)
    : QMainWindow(parent)
    , m_offlineMode(offlineMode)
    , m_dbUri(dbUri)
{
    setWindowTitle("BLACKBOY Studio OS — VFX Pipeline");
    setMinimumSize(1200, 720);

    // Maximise on startup (desktop)
    QRect screen = QApplication::primaryScreen()->geometry();
    setGeometry(screen.width() * 0.05, screen.height() * 0.05,
                screen.width() * 0.9, screen.height() * 0.9);

    // ── Controllers ──────────────────────────────────────────────────────────
    m_db        = std::make_unique<DbManager>(this);
    m_ws        = std::make_unique<WebSocketClient>(this);
    m_bidEngine = std::make_unique<BidEngine>(this);
    m_shotCtrl  = std::make_unique<ShotController>(m_db.get(), this);
    m_bidCtrl   = std::make_unique<BidController>(m_db.get(), m_ws.get(), this);

    setupUI();
    setupMenuBar();
    setupToolBar();
    setupTrayIcon();
    setupConnections();

    // ── Timer ────────────────────────────────────────────────────────────────
    m_statusTimer = new QTimer(this);
    m_statusTimer->setInterval(1000);
    connect(m_statusTimer, &QTimer::timeout, this, &MainWindow::onStatusTimer);
    m_statusTimer->start();

    // ── Connect to DB & WS ───────────────────────────────────────────────────
    connectDatabase();
    if (!m_offlineMode)
        connectWebSocket();

    qDebug() << "[MainWindow] Initialised";
}

MainWindow::~MainWindow() = default;

// ─── setupUI ──────────────────────────────────────────────────────────────────
void MainWindow::setupUI() {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* rootLayout = new QVBoxLayout(central);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);

    setupTopBar();
    setupStatsBar();
    setupMainArea();
    setupStatusBar();

    rootLayout->addWidget(m_topBar);
    rootLayout->addWidget(m_statsBar);
    rootLayout->addWidget(m_mainSplitter, 1);
}

// ─── setupTopBar ──────────────────────────────────────────────────────────────
void MainWindow::setupTopBar() {
    m_topBar = new QWidget(this);
    m_topBar->setFixedHeight(52);
    m_topBar->setObjectName("topBar");

    QHBoxLayout* layout = new QHBoxLayout(m_topBar);
    layout->setContentsMargins(16, 0, 16, 0);
    layout->setSpacing(12);

    // Logo
    QLabel* logoImg = new QLabel;
    logoImg->setPixmap(QPixmap(":/icons/logo.png").scaled(32, 32,
                       Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QLabel* logoText = new QLabel;
    logoText->setObjectName("logoText");
    logoText->setText("<b>BLACKBOY</b><br/><span style='font-size:9px;"
                      "color:#e11d48;letter-spacing:4px'>VFX PIPELINE</span>");

    layout->addWidget(logoImg);
    layout->addWidget(logoText);
    layout->addSpacing(16);

    // Navigation buttons
    const QStringList navItems = {"SHOTS","SEQUENCES","REVIEW","FINANCE","ADMIN"};
    const QStringList navSlots = {"shots","sequences","review","finance","admin"};

    for (int i = 0; i < navItems.size(); ++i) {
        QPushButton* btn = new QPushButton(navItems[i], m_topBar);
        btn->setObjectName(i == 0 ? "navBtnActive" : "navBtn");
        btn->setFixedHeight(32);
        btn->setCursor(Qt::PointingHandCursor);

        // Connect to appropriate slot
        if      (i == 0) connect(btn, &QPushButton::clicked, this, &MainWindow::showShotsPage);
        else if (i == 1) connect(btn, &QPushButton::clicked, this, &MainWindow::showSequencesPage);
        else if (i == 2) connect(btn, &QPushButton::clicked, this, &MainWindow::showReviewPage);
        else if (i == 3) connect(btn, &QPushButton::clicked, this, &MainWindow::showFinancePage);
        else if (i == 4) connect(btn, &QPushButton::clicked, this, &MainWindow::showAdminPage);

        layout->addWidget(btn);
    }

    layout->addStretch();

    // DB status
    m_dbStatusLabel = new QLabel("● OFFLINE", m_topBar);
    m_dbStatusLabel->setObjectName("statusLabel");

    // WS status
    m_wsStatusLabel = new QLabel("WS: —", m_topBar);
    m_wsStatusLabel->setObjectName("statusLabel");

    // Mode
    m_modeLabel = new QLabel(m_offlineMode ? "SQLite" : "MongoDB", m_topBar);
    m_modeLabel->setObjectName("modeLabel");

    layout->addWidget(m_dbStatusLabel);
    layout->addWidget(m_wsStatusLabel);
    layout->addWidget(m_modeLabel);
}

// ─── setupStatsBar ────────────────────────────────────────────────────────────
void MainWindow::setupStatsBar() {
    m_statsWidget = new StatsBarWidget(this);
    m_statsBar = m_statsWidget;
}

// ─── setupMainArea ────────────────────────────────────────────────────────────
void MainWindow::setupMainArea() {
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->setHandleWidth(1);

    // ── Left: Shot table ─────────────────────────────────────────────────────
    m_shotTable = new ShotTableWidget(this);
    m_mainSplitter->addWidget(m_shotTable);

    // ── Right: Bid panel ─────────────────────────────────────────────────────
    m_bidPanel = new BidPanelWidget(this);
    m_mainSplitter->addWidget(m_bidPanel);

    // 55% / 45% split
    m_mainSplitter->setSizes({660, 540});
    m_mainSplitter->setCollapsible(0, false);
    m_mainSplitter->setCollapsible(1, false);
}

// ─── setupStatusBar ───────────────────────────────────────────────────────────
void MainWindow::setupStatusBar() {
    m_clockLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_clockLabel);
    statusBar()->showMessage("Ready");
}

// ─── setupMenuBar ─────────────────────────────────────────────────────────────
void MainWindow::setupMenuBar() {
    // ── File ─────────────────────────────────────────────────────────────────
    QMenu* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("New Shot...",    this, &MainWindow::onNewShot,    QKeySequence::New);
    fileMenu->addAction("New Project...", this, &MainWindow::onNewProject);
    fileMenu->addSeparator();
    fileMenu->addAction("Save",           this, &MainWindow::onSaveSelected, QKeySequence::Save);
    fileMenu->addAction("Export Report...", this, &MainWindow::onExportReport);
    fileMenu->addSeparator();
    fileMenu->addAction("Settings...",    this, &MainWindow::onOpenSettings);
    fileMenu->addSeparator();
    fileMenu->addAction("Quit",           qApp, &QApplication::quit, QKeySequence::Quit);

    // ── Edit ─────────────────────────────────────────────────────────────────
    QMenu* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("Select All", m_shotTable, &ShotTableWidget::selectAll, QKeySequence::SelectAll);

    // ── View ─────────────────────────────────────────────────────────────────
    QMenu* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Shots",     this, &MainWindow::showShotsPage);
    viewMenu->addAction("Finance",   this, &MainWindow::showFinancePage);
    viewMenu->addAction("Heatmap",   this, [this]{ m_heatmap && m_heatmap->show(); });
    viewMenu->addSeparator();
    viewMenu->addAction("Notifications Panel",
                        [this]{ m_notifPanel && m_notifPanel->setVisible(!m_notifPanel->isVisible()); });

    // ── Help ─────────────────────────────────────────────────────────────────
    QMenu* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("Check for Updates...", this, &MainWindow::onCheckForUpdates);
    helpMenu->addAction("About BBStudioOS", [this]{
        QMessageBox::about(this, "About BLACKBOY Studio OS",
            "<b>BLACKBOY Studio OS v1.0.0</b><br/>"
            "Production-grade VFX Pipeline + Financial Intelligence<br/><br/>"
            "Tech Stack: C++ · Qt 6 · MongoDB · gRPC · WebSocket<br/>"
            "Platform: Windows · macOS · Linux · Android · iOS");
    });
}

// ─── setupToolBar ─────────────────────────────────────────────────────────────
void MainWindow::setupToolBar() {
    QToolBar* tb = addToolBar("Main");
    tb->setMovable(false);
    tb->setIconSize(QSize(18, 18));

    tb->addAction("+ New Shot",    this, &MainWindow::onNewShot);
    tb->addAction("+ New Project", this, &MainWindow::onNewProject);
    tb->addSeparator();
    tb->addAction("⟳ Refresh",    this, &MainWindow::refreshAllData);
    tb->addSeparator();
    tb->addAction("⚙ Settings",   this, &MainWindow::onOpenSettings);
}

// ─── setupTrayIcon ────────────────────────────────────────────────────────────
void MainWindow::setupTrayIcon() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;

    m_trayIcon = new QSystemTrayIcon(
        QIcon(QPixmap(":/icons/logo.png").scaled(16, 16)), this);
    m_trayMenu = new QMenu(this);
    m_trayMenu->addAction("Show", this, &MainWindow::show);
    m_trayMenu->addAction("Quit", qApp, &QApplication::quit);
    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->setToolTip("BLACKBOY Studio OS");
    m_trayIcon->show();
}

// ─── setupConnections ─────────────────────────────────────────────────────────
void MainWindow::setupConnections() {
    // DB signals
    connect(m_db.get(), &DbManager::connected,
            this,        &MainWindow::onDbConnected);
    connect(m_db.get(), &DbManager::errorOccurred,
            this,        &MainWindow::onDbError);
    connect(m_db.get(), &DbManager::shotCreated,
            this,        &MainWindow::onShotCreated);
    connect(m_db.get(), &DbManager::bidUpdated,
            this,        &MainWindow::onBidUpdated);
    connect(m_db.get(), &DbManager::overAllocationDetected,
            this,        &MainWindow::onOverAllocation);

    // WebSocket signals
    connect(m_ws.get(), &WebSocketClient::connected,
            this,        &MainWindow::onWsConnected);
    connect(m_ws.get(), &WebSocketClient::disconnected,
            this,        &MainWindow::onWsDisconnected);
    connect(m_ws.get(), &WebSocketClient::eventReceived,
            this,        &MainWindow::onWsEvent);
    connect(m_ws.get(), &WebSocketClient::overAllocationAlert,
            this,        &MainWindow::onRemoteOverAllocation);

    // Shot table → Bid panel selection
    connect(m_shotTable, &ShotTableWidget::shotSelected,
            m_bidPanel,  &BidPanelWidget::loadShot);
    connect(m_shotTable, &ShotTableWidget::shotSelected,
            m_bidCtrl.get(), &BidController::onShotSelected);

    // Bid panel → DB save
    connect(m_bidPanel, &BidPanelWidget::shotSaveRequested,
            m_bidCtrl.get(), &BidController::saveBids);

    // Bid controller feedback
    connect(m_bidCtrl.get(), &BidController::savedSuccessfully,
            m_shotTable, &ShotTableWidget::refreshShot);
    connect(m_bidCtrl.get(), &BidController::overAllocationDetected,
            m_bidPanel,  &BidPanelWidget::showOverAllocationWarning);
}

// ─── Database ─────────────────────────────────────────────────────────────────
void MainWindow::connectDatabase() {
    statusBar()->showMessage("Connecting to database...");
    m_db->connect(m_dbUri, "bb_studio_os");
}

void MainWindow::connectWebSocket() {
    m_ws->connectToServer("ws://localhost:8080/ws");
    m_ws->subscribeToProject(m_currentProjectId);
}

void MainWindow::onDbConnected() {
    m_dbStatusLabel->setText("● ONLINE");
    m_dbStatusLabel->setStyleSheet("color:#22c55e;");
    statusBar()->showMessage("Database connected", 3000);
    refreshAllData();
}

void MainWindow::onDbError(const QString& msg) {
    m_dbStatusLabel->setText("● ERROR");
    m_dbStatusLabel->setStyleSheet("color:#ef4444;");
    statusBar()->showMessage("DB Error: " + msg, 5000);
}

void MainWindow::onShotCreated(const Shot& shot) {
    m_shotTable->addShot(shot);
    m_statsWidget->refresh(m_db->getAllShots(m_currentProjectId));
    showNotification("Shot Created", shot.code + " added to pipeline");
}

void MainWindow::onBidUpdated(const Shot& shot) {
    m_shotTable->refreshShot(shot);
    m_statsWidget->refresh(m_db->getAllShots(m_currentProjectId));
}

void MainWindow::onOverAllocation(const Shot& shot, double amount) {
    showOverAllocationAlert(shot.code, amount);
    m_ws->publishOverAllocation(shot, amount);
}

// ─── Navigation ───────────────────────────────────────────────────────────────
void MainWindow::showShotsPage()    { m_pageStack ? m_pageStack->setCurrentIndex(0) : void(); }
void MainWindow::showSequencesPage(){ statusBar()->showMessage("Sequences view — coming soon"); }
void MainWindow::showReviewPage()   { statusBar()->showMessage("Review system — coming soon"); }
void MainWindow::showFinancePage()  { statusBar()->showMessage("Finance view — coming soon"); }
void MainWindow::showAdminPage()    { statusBar()->showMessage("Admin panel — coming soon"); }

// ─── Actions ──────────────────────────────────────────────────────────────────
void MainWindow::onNewShot() {
    AddShotDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        Shot shot = dlg.getShot();
        shot.projectId  = m_currentProjectId;
        m_db->insertShot(shot);
    }
}

void MainWindow::onNewProject() {
    ProjectDialog dlg(this);
    dlg.exec();
}

void MainWindow::onSaveSelected() {
    m_bidPanel->triggerSave();
    statusBar()->showMessage("Saved", 2000);
}

void MainWindow::onExportReport() {
    QString path = QFileDialog::getSaveFileName(
        this, "Export Report", QDir::homePath() + "/bb_report.json",
        "JSON Files (*.json);;CSV Files (*.csv)");
    if (!path.isEmpty())
        m_shotCtrl->exportReport(path, m_currentProjectId);
}

void MainWindow::onOpenSettings() {
    SettingsDialog dlg(this);
    dlg.exec();
}

void MainWindow::onCheckForUpdates() {
    statusBar()->showMessage("Checking for updates...");
    // In production: call Firebase check endpoint
    QMessageBox::information(this, "Updates",
        "BLACKBOY Studio OS v1.0.0\nYou are on the latest version.");
}

// ─── WebSocket ────────────────────────────────────────────────────────────────
void MainWindow::onWsConnected() {
    m_wsStatusLabel->setText("WS: ●");
    m_wsStatusLabel->setStyleSheet("color:#22c55e;");
    statusBar()->showMessage("Realtime sync active", 3000);
}

void MainWindow::onWsDisconnected() {
    m_wsStatusLabel->setText("WS: ○");
    m_wsStatusLabel->setStyleSheet("color:#71717a;");
}

void MainWindow::onWsEvent(const RealtimeEvent& ev) {
    if (ev.type == RealtimeEvent::Type::ShotUpdated) {
        Shot s = Shot::fromJson(ev.payload);
        m_shotTable->refreshShot(s);
    }
}

void MainWindow::onRemoteOverAllocation(const QString& shotCode, double amount) {
    showOverAllocationAlert(shotCode, amount);
}

// ─── Helpers ──────────────────────────────────────────────────────────────────
void MainWindow::refreshAllData() {
    QVector<Shot> shots = m_db->getAllShots(m_currentProjectId);
    m_shotTable->loadShots(shots);
    m_statsWidget->refresh(shots);
    statusBar()->showMessage(QString("Loaded %1 shots").arg(shots.size()), 3000);
}

void MainWindow::showNotification(const QString& title, const QString& msg) {
    if (m_trayIcon)
        m_trayIcon->showMessage(title, msg, QSystemTrayIcon::Information, 3000);
    statusBar()->showMessage(title + ": " + msg, 4000);
    m_notifCount++;
}

void MainWindow::showOverAllocationAlert(const QString& shotCode, double amount) {
    statusBar()->showMessage(
        QString("⚠ OVER-ALLOCATION: %1 is +$%2K over budget")
            .arg(shotCode).arg(amount, 0, 'f', 2), 8000);

    if (m_trayIcon)
        m_trayIcon->showMessage("⚠ Over-Allocation Detected",
            QString("%1 exceeds shot bid by $%2K").arg(shotCode).arg(amount, 0, 'f', 2),
            QSystemTrayIcon::Warning, 5000);
}

void MainWindow::onStatusTimer() {
    m_clockLabel->setText(QDateTime::currentDateTime().toString("hh:mm:ss"));
}

void MainWindow::updateConnectionStatus() {
    bool dbOk = m_db->isConnected();
    m_dbStatusLabel->setText(dbOk ? "● ONLINE" : "● OFFLINE");
    m_dbStatusLabel->setStyleSheet(dbOk ? "color:#22c55e;" : "color:#71717a;");
}

// ─── Events ───────────────────────────────────────────────────────────────────
void MainWindow::closeEvent(QCloseEvent* event) {
    // Minimise to tray instead of close
    if (m_trayIcon && m_trayIcon->isVisible()) {
        hide();
        event->ignore();
    } else {
        m_ws->disconnect();
        event->accept();
    }
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    // Responsive: on narrow screens, collapse bid panel
    if (width() < 900 && m_mainSplitter)
        m_mainSplitter->setSizes({width(), 0});
    else if (m_mainSplitter)
        m_mainSplitter->setSizes({static_cast<int>(width() * 0.55),
                                   static_cast<int>(width() * 0.45)});
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_F5)     refreshAllData();
    if (event->key() == Qt::Key_Escape) statusBar()->clearMessage();
    QMainWindow::keyPressEvent(event);
}

} // namespace BB
