// src/shared/network/api_client.h
#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonDocument>
namespace BB {
class ApiClient : public QObject {
    Q_OBJECT
public:
    explicit ApiClient(QObject* parent = nullptr);
    void setBaseUrl(const QString& url) { m_base = url; }
    void setAuthToken(const QString& t) { m_token = t; }
    void get(const QString& path);
    void post(const QString& path, const QJsonObject& body);
    void put(const QString& path, const QJsonObject& body);
    void del(const QString& path);
signals:
    void replyReady(int statusCode, const QJsonDocument& doc);
    void errorOccurred(const QString& msg);
private:
    QNetworkAccessManager* m_mgr   = nullptr;
    QString                m_base  = "http://localhost:8080";
    QString                m_token;
    void handleReply(QNetworkReply* reply);
    QNetworkRequest makeRequest(const QString& path) const;
};
} // namespace BB
