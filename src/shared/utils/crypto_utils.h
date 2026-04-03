// src/shared/utils/crypto_utils.h
#pragma once
#include <QString>
#include <QJsonObject>
namespace BB {
class CryptoUtils {
public:
    static CryptoUtils& instance();
    bool load(); bool save();
    QString get(const QString& key, const QString& def = "") const;
    void    set(const QString& key, const QString& val);
    bool    isLicenseValid() const { return true; } // stub
};
} // namespace BB
