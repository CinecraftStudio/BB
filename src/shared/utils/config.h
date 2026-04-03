// src/shared/utils/config.h
#pragma once
#include <QString>
#include <QJsonObject>
namespace BB {
class Config {
public:
    static Config& instance();
    bool load(); bool save();
    QString get(const QString& key, const QString& def = "") const;
    void    set(const QString& key, const QString& val);
    bool    isLicenseValid() const { return true; } // stub
};
} // namespace BB
