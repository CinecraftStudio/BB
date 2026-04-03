// src/shared/utils/logger.cpp
#include "logger.h"
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QTextStream>
namespace BB {
static QString g_logFile;
static void writeLog(const QString& level, const QString& msg) {
    QString line = QString("[%1][%2] %3")
        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
        .arg(level).arg(msg);
    qDebug() << line;
    if (!g_logFile.isEmpty()) {
        QFile f(g_logFile);
        if (f.open(QIODevice::Append|QIODevice::Text))
            QTextStream(&f) << line << "\n";
    }
}
void Logger::init(const QString& lf) { g_logFile = lf; }
void Logger::info(const QString& m)  { writeLog("INFO", m); }
void Logger::warn(const QString& m)  { writeLog("WARN", m); }
void Logger::error(const QString& m) { writeLog("ERR ", m); }
void Logger::debug(const QString& m) { writeLog("DBG ", m); }
} // namespace BB
