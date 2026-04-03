// =============================================================================
// BLACKBOY Studio OS — Backend Server Entry Point
// File: src/backend/server_main.cpp
// Language: C++17  |  Framework: Qt 6 (Network + WebSockets)
// Runs: REST API on :8000 | WebSocket on :8080 | gRPC on :50051
// =============================================================================
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QTimer>
#include <QDebug>

#include "rest/rest_server.h"
#include "ws/ws_server.h"
#include "notifications/notification_service.h"
#include "license/license_server.h"
#include "update/update_checker.h"
#include "../shared/database/db_manager.h"
#include "../shared/utils/logger.h"

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("BBStudioOS-Server");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("BLACKBOY Studios");

    // ── CLI ──────────────────────────────────────────────────────────────────
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addVersionOption();

    QCommandLineOption restPortOpt("rest-port",  "REST API port",      "port", "8000");
    QCommandLineOption wsPortOpt  ("ws-port",    "WebSocket port",     "port", "8080");
    QCommandLineOption grpcPortOpt("grpc-port",  "gRPC port",          "port", "50051");
    QCommandLineOption dbUriOpt   ("db",         "MongoDB URI",        "uri",  "mongodb://localhost:27017");
    QCommandLineOption dbNameOpt  ("db-name",    "Database name",      "name", "bb_studio_os");
    QCommandLineOption logLevelOpt("log-level",  "Log level (0-3)",    "level","1");

    cli.addOption(restPortOpt);
    cli.addOption(wsPortOpt);
    cli.addOption(grpcPortOpt);
    cli.addOption(dbUriOpt);
    cli.addOption(dbNameOpt);
    cli.addOption(logLevelOpt);
    cli.process(app);

    quint16 restPort  = cli.value(restPortOpt).toUShort();
    quint16 wsPort    = cli.value(wsPortOpt).toUShort();
    QString dbUri     = cli.value(dbUriOpt);
    QString dbName    = cli.value(dbNameOpt);

    // ── Logger ───────────────────────────────────────────────────────────────
    BB::Logger::init();
    BB::Logger::info("=== BLACKBOY Studio OS — Backend Server v1.0.0 ===");
    BB::Logger::info(QString("REST  → port %1").arg(restPort));
    BB::Logger::info(QString("WS    → port %1").arg(wsPort));
    BB::Logger::info(QString("DB    → %1 / %2").arg(dbUri).arg(dbName));

    // ── Database ─────────────────────────────────────────────────────────────
    auto* db = new BB::DbManager(&app);
    if (!db->connect(dbUri, dbName)) {
        qCritical() << "[Server] Database connection failed — exiting";
        return 1;
    }
    BB::Logger::info("Database connected OK");

    // ── Notification service ─────────────────────────────────────────────────
    auto* notifSvc = new BB::NotificationService(db, &app);

    // ── WebSocket server ─────────────────────────────────────────────────────
    auto* wsServer = new BB::WsServer(wsPort, db, notifSvc, &app);
    if (!wsServer->start()) {
        qCritical() << "[Server] WebSocket server failed to start on port" << wsPort;
        return 2;
    }
    BB::Logger::info(QString("WebSocket server listening on port %1").arg(wsPort));

    // ── REST server ───────────────────────────────────────────────────────────
    auto* restServer = new BB::RestServer(restPort, db, wsServer, notifSvc, &app);
    if (!restServer->start()) {
        qCritical() << "[Server] REST server failed to start on port" << restPort;
        return 3;
    }
    BB::Logger::info(QString("REST API server listening on port %1").arg(restPort));

    // ── License server ────────────────────────────────────────────────────────
    auto* licServer = new BB::LicenseServer(db, &app);
    licServer->start();

    // ── Update checker ────────────────────────────────────────────────────────
    auto* updChecker = new BB::UpdateChecker(&app);
    updChecker->checkOnStartup();

    // ── Graceful shutdown on SIGINT / SIGTERM ─────────────────────────────────
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&]{
        BB::Logger::info("Server shutting down...");
        wsServer->stop();
        restServer->stop();
        db->disconnect();
        BB::Logger::info("Shutdown complete.");
    });

    BB::Logger::info("All services running. Press Ctrl+C to stop.");
    return app.exec();
}
