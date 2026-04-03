// src/shared/utils/logger.h
#pragma once
#include <QString>
namespace BB {
class Logger {
public:
    static void init(const QString& logFile = "");
    static void info(const QString& msg);
    static void warn(const QString& msg);
    static void error(const QString& msg);
    static void debug(const QString& msg);
};
} // namespace BB
