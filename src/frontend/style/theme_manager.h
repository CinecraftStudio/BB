// =============================================================================
// BLACKBOY Studio OS — Theme Manager
// File: src/frontend/style/theme_manager.h + .cpp
// =============================================================================
#pragma once

#include <QApplication>
#include <QPalette>
#include <QString>

namespace BB {

class ThemeManager {
public:
    static ThemeManager& instance();

    void applyDarkGlassmorphism(QApplication& app);
    void loadStylesheet(const QString& path);
    void reloadTheme(QApplication& app);

    // CSS colour tokens (mirrored in QSS)
    static constexpr const char* BG       = "#09090b";
    static constexpr const char* BG1      = "#0f0f11";
    static constexpr const char* BG2      = "#18181b";
    static constexpr const char* BG3      = "#27272a";
    static constexpr const char* ACCENT   = "#e11d48";
    static constexpr const char* ACCENT2  = "#f97316";
    static constexpr const char* GREEN    = "#22c55e";
    static constexpr const char* YELLOW   = "#eab308";
    static constexpr const char* RED      = "#ef4444";
    static constexpr const char* TEXT     = "#fafafa";
    static constexpr const char* MUTED    = "#a1a1aa";
    static constexpr const char* MUTED2   = "#71717a";
    static constexpr const char* BORDER   = "#27272a";

private:
    ThemeManager() = default;
    QPalette buildDarkPalette() const;
};

} // namespace BB

// ─── Implementation ───────────────────────────────────────────────────────────

#include "theme_manager.h"
#include <QFile>
#include <QDebug>
#include <QColor>

namespace BB {

ThemeManager& ThemeManager::instance() {
    static ThemeManager inst;
    return inst;
}

void ThemeManager::applyDarkGlassmorphism(QApplication& app) {
    // Set Qt palette
    app.setPalette(buildDarkPalette());
    app.setStyle("Fusion");

    // Load QSS stylesheet
    QFile f(":/styles/dark_theme.qss");
    if (f.open(QFile::ReadOnly | QFile::Text)) {
        QString qss = QString::fromUtf8(f.readAll());
        app.setStyleSheet(qss);
        qDebug() << "[Theme] Dark glassmorphism applied";
    } else {
        qWarning() << "[Theme] Could not load dark_theme.qss — using palette only";
    }
}

QPalette ThemeManager::buildDarkPalette() const {
    QPalette p;
    QColor bg      = QColor(BG);
    QColor bg2     = QColor(BG2);
    QColor bg3     = QColor(BG3);
    QColor text    = QColor(TEXT);
    QColor muted   = QColor(MUTED);
    QColor accent  = QColor(ACCENT);
    QColor border  = QColor(BORDER);

    p.setColor(QPalette::Window,          bg);
    p.setColor(QPalette::WindowText,      text);
    p.setColor(QPalette::Base,            bg2);
    p.setColor(QPalette::AlternateBase,   bg);
    p.setColor(QPalette::Text,            text);
    p.setColor(QPalette::BrightText,      Qt::white);
    p.setColor(QPalette::Button,          bg3);
    p.setColor(QPalette::ButtonText,      text);
    p.setColor(QPalette::Highlight,       accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link,            accent);
    p.setColor(QPalette::LinkVisited,     QColor(ACCENT2));
    p.setColor(QPalette::ToolTipBase,     bg2);
    p.setColor(QPalette::ToolTipText,     text);
    p.setColor(QPalette::PlaceholderText, muted);

    // Disabled state
    p.setColor(QPalette::Disabled, QPalette::Text,       muted);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    p.setColor(QPalette::Disabled, QPalette::WindowText, muted);

    return p;
}

} // namespace BB
