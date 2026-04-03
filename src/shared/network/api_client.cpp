// src/shared/network/api_client.cpp
#include "api_client.h"
#include <QNetworkRequest>
#include <QUrl>
namespace BB {
ApiClient::ApiClient(QObject* p) : QObject(p) {
    m_mgr = new QNetworkAccessManager(this);
}
QNetworkRequest ApiClient::makeRequest(const QString& path) const {
    QNetworkRequest req(QUrl(m_base + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!m_token.isEmpty())
        req.setRawHeader("Authorization", ("Bearer " + m_token).toUtf8());
    return req;
}
void ApiClient::handleReply(QNetworkReply* r) {
    connect(r, &QNetworkReply::finished, this, [this, r]{
        int code = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QJsonDocument doc = QJsonDocument::fromJson(r->readAll());
        if (r->error() != QNetworkReply::NoError)
            emit errorOccurred(r->errorString());
        else
            emit replyReady(code, doc);
        r->deleteLater();
    });
}
void ApiClient::get(const QString& p) { handleReply(m_mgr->get(makeRequest(p))); }
void ApiClient::post(const QString& p, const QJsonObject& b) {
    handleReply(m_mgr->post(makeRequest(p), QJsonDocument(b).toJson(QJsonDocument::Compact)));
}
void ApiClient::put(const QString& p, const QJsonObject& b) {
    handleReply(m_mgr->put(makeRequest(p), QJsonDocument(b).toJson(QJsonDocument::Compact)));
}
void ApiClient::del(const QString& p) { handleReply(m_mgr->deleteResource(makeRequest(p))); }
} // namespace BB
