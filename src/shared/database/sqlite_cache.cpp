// src/shared/database/sqlite_cache.cpp
#include "sqlite_cache.h"
#include <QSqlDatabase>
#include <QSqlQuery>
namespace BB {
SqliteCache::SqliteCache(QObject* p) : QObject(p) {}
bool SqliteCache::open(const QString& path) {
    m_path = path;
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE","cache_conn");
    db.setDatabaseName(path);
    if (!db.open()) return false;
    QSqlQuery q(db);
    q.exec("CREATE TABLE IF NOT EXISTS kv(key TEXT PRIMARY KEY, val TEXT)");
    return true;
}
void SqliteCache::set(const QString& k, const QString& v) {
    QSqlQuery q(QSqlDatabase::database("cache_conn"));
    q.prepare("INSERT OR REPLACE INTO kv(key,val) VALUES(?,?)");
    q.addBindValue(k); q.addBindValue(v); q.exec();
}
QString SqliteCache::get(const QString& k, const QString& def) const {
    QSqlQuery q(QSqlDatabase::database("cache_conn"));
    q.prepare("SELECT val FROM kv WHERE key=?"); q.addBindValue(k); q.exec();
    return q.next() ? q.value(0).toString() : def;
}
void SqliteCache::remove(const QString& k) {
    QSqlQuery q(QSqlDatabase::database("cache_conn"));
    q.prepare("DELETE FROM kv WHERE key=?"); q.addBindValue(k); q.exec();
}
void SqliteCache::clear() {
    QSqlQuery q(QSqlDatabase::database("cache_conn"));
    q.exec("DELETE FROM kv");
}
} // namespace BB
