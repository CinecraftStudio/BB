// src/shared/database/sqlite_cache.h
#pragma once
#include <QObject>
#include <QString>
#include <QVariantMap>
namespace BB {
class SqliteCache : public QObject {
    Q_OBJECT
public:
    explicit SqliteCache(QObject* parent = nullptr);
    bool  open(const QString& path);
    void  set(const QString& key, const QString& val);
    QString get(const QString& key, const QString& def = "") const;
    void  remove(const QString& key);
    void  clear();
private:
    QString m_path;
};
} // namespace BB
