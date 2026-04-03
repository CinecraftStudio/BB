// =============================================================================
// BLACKBOY Studio OS — Backend Server Entry Point
// File: src/backend/main_server.cpp
// Language: C++17  |  Framework: Qt Network + WebSockets
// Serves: REST API + WebSocket realtime + gRPC (optional)
// =============================================================================
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QJsonDocument>
#include <QDebug>
#include <csignal>

#include "server/rest_server.h"
#include "server/websocket_server.h"
#include "../shared/database/db_manager.h"
#include "../shared/utils/logger.h"

// ── Graceful shutdown ─────────────────────────────────────────────────────────
static QCoreApplication* g_app = nullptr;

void signalHandler(int sig) {
    qDebug() << "[Server] Signal" << sig << "— shutting down gracefully";
    if (g_app) g_app->quit();
}

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    g_app = &app;

    app.setApplicationName("BBServer");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("BLACKBOY Studios");

    // ── Signal handlers ───────────────────────────────────────────────────────
    std::signal(SIGINT,  signalHandler);
    std::signal(SIGTERM, signalHandler);

    // ── CLI args ──────────────────────────────────────────────────────────────
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addVersionOption();

    QCommandLineOption portOpt("port", "REST API port (default: 8081)", "port", "8081");
    QCommandLineOption wsPortOpt("ws-port", "WebSocket port (default: 8080)", "port", "8080");
    QCommandLineOption dbOpt("db", "MongoDB URI", "uri", "mongodb://localhost:27017");
    QCommandLineOption dbNameOpt("db-name", "Database name", "name", "bb_studio_os");
    QCommandLineOption hostOpt("host", "Bind host (default: 0.0.0.0)", "host", "0.0.0.0");

    cli.addOption(portOpt);
    cli.addOption(wsPortOpt);
    cli.addOption(dbOpt);
    cli.addOption(dbNameOpt);
    cli.addOption(hostOpt);
    cli.process(app);

    quint16 restPort = cli.value(portOpt).toUShort();
    quint16 wsPort   = cli.value(wsPortOpt).toUShort();
    QString dbUri    = cli.value(dbOpt);
    QString dbName   = cli.value(dbNameOpt);
    QString host     = cli.value(hostOpt);

    // ── Logger ────────────────────────────────────────────────────────────────
    BB::Logger::init();
    BB::Logger::info("=== BLACKBOY Studio OS Server v1.0.0 ===");
    BB::Logger::info(QString("REST : http://%1:%2").arg(host).arg(restPort));
    BB::Logger::info(QString("WS   : ws://%1:%2/ws").arg(host).arg(wsPort));
    BB::Logger::info(QString("DB   : %1 / %2").arg(dbUri).arg(dbName));

    // ── Database ──────────────────────────────────────────────────────────────
    auto* db = new BB::DbManager(&app);
    if (!db->connect(dbUri, dbName)) {
        qCritical() << "[Server] Database connection failed — aborting";
        return 1;
    }

    // ── REST API Server ───────────────────────────────────────────────────────
    auto* restServer = new BB::RestServer(db, &app);
    if (!restServer->listen(QHostAddress(host), restPort)) {
        qCritical() << "[Server] REST server failed to start on port" << restPort;
        return 1;
    }
    BB::Logger::info(QString("REST server listening on port %1").arg(restPort));

    // ── WebSocket Server ──────────────────────────────────────────────────────
    auto* wsServer = new BB::WebSocketServer(db, &app);
    if (!wsServer->listen(QHostAddress(host), wsPort)) {
        qCritical() << "[Server] WebSocket server failed on port" << wsPort;
        return 1;
    }
    BB::Logger::info(QString("WebSocket server listening on port %1").arg(wsPort));

    // ── Cross-link: REST → WS broadcast ──────────────────────────────────────
    QObject::connect(db, &BB::DbManager::bidUpdated,
                     wsServer, &BB::WebSocketServer::broadcastShotUpdate);
    QObject::connect(db, &BB::DbManager::shotCreated,
                     wsServer, &BB::WebSocketServer::broadcastShotCreated);
    QObject::connect(db, &BB::DbManager::overAllocationDetected,
                     wsServer, &BB::WebSocketServer::broadcastOverAllocation);

    BB::Logger::info("Server ready. Waiting for connections...");
    return app.exec();
}
