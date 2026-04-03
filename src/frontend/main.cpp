// =============================================================================
// BLACKBOY Studio OS — Application Entry Point
// File: src/frontend/main.cpp
// Language: C++17  |  Framework: Qt 6
// =============================================================================
#include <QApplication>
#include <QSplashScreen>
#include <QPixmap>
#include <QFont>
#include <QFontDatabase>
#include <QSettings>
#include <QCommandLineParser>
#include <QDir>
#include <QStandardPaths>

#include "mainwindow.h"
#include "style/theme_manager.h"
#include "dialogs/license_dialog.h"
#include "../shared/utils/license_manager.h"
#include "../shared/utils/logger.h"

int main(int argc, char* argv[]) {
    // ── Qt Application setup ─────────────────────────────────────────────────
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("BLACKBOY Studio OS");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("BLACKBOY Studios");
    app.setOrganizationDomain("blackboy.studio");

    // ── Command-line args ────────────────────────────────────────────────────
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addVersionOption();
    QCommandLineOption offlineOpt("offline", "Run in offline/SQLite mode");
    QCommandLineOption dbUriOpt("db", "MongoDB URI", "uri", "mongodb://localhost:27017");
    cli.addOption(offlineOpt);
    cli.addOption(dbUriOpt);
    cli.process(app);

    bool offlineMode = cli.isSet(offlineOpt);
    QString dbUri    = cli.value(dbUriOpt);

    // ── Logger init ──────────────────────────────────────────────────────────
    BB::Logger::init();
    BB::Logger::info("BLACKBOY Studio OS v1.0.0 starting...");

    // ── Register custom fonts ────────────────────────────────────────────────
    QFontDatabase::addApplicationFont(":/fonts/SpaceGrotesk-Regular.ttf");
    QFontDatabase::addApplicationFont(":/fonts/SpaceGrotesk-Bold.ttf");
    QFontDatabase::addApplicationFont(":/fonts/JetBrainsMono-Regular.ttf");

    QFont appFont("Space Grotesk", 10);
    app.setFont(appFont);

    // ── Dark glassmorphism theme ──────────────────────────────────────────────
    BB::ThemeManager::instance().applyDarkGlassmorphism(app);

    // ── Splash screen ─────────────────────────────────────────────────────────
    QPixmap splashPix(":/icons/logo.png");
    QSplashScreen splash(splashPix.scaled(400, 400, Qt::KeepAspectRatio,
                                           Qt::SmoothTransformation));
    splash.setStyleSheet("background:#09090b; border-radius:12px;");
    splash.show();
    splash.showMessage("Initialising...", Qt::AlignBottom | Qt::AlignHCenter,
                       QColor("#e11d48"));
    app.processEvents();

    // ── License check ─────────────────────────────────────────────────────────
    BB::LicenseManager licMgr;
    if (!licMgr.isLicenseValid()) {
        BB::LicenseDialog licDlg;
        splash.hide();
        if (licDlg.exec() != QDialog::Accepted) {
            return 0;  // exit if license declined
        }
        splash.show();
    }

    splash.showMessage("Connecting to database...",
                       Qt::AlignBottom | Qt::AlignHCenter, QColor("#e11d48"));
    app.processEvents();

    // ── Main window ───────────────────────────────────────────────────────────
    BB::MainWindow mainWin(offlineMode, dbUri);
    mainWin.show();
    splash.finish(&mainWin);

    BB::Logger::info("Application window shown.");
    return app.exec();
}
