#include "BookInfoService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>

BookInfoService::BookInfoService(QObject* parent) : QObject(parent)
{
    m_manager = new QNetworkAccessManager(this);
    connect(m_manager, &QNetworkAccessManager::finished, this, &BookInfoService::onFinished);
}

void BookInfoService::search(const QString& title)
{
    // Адрес вида: https://openlibrary.org/search.json?title=...&limit=1&fields=...
    QUrl url("https://openlibrary.org/search.json");
    QUrlQuery query;
    query.addQueryItem("title", title);
    query.addQueryItem("limit", "1");
    query.addQueryItem("fields", "title,author_name,first_publish_year");
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "LibraryApp/1.0 (student project)");
    m_manager->get(request);        // запрос асинхронный: ответ придёт в onFinished
}

void BookInfoService::onFinished(QNetworkReply* reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        emit failed("Ошибка сети: " + reply->errorString());
        return;
    }

    BookInfo info = parse(reply->readAll());
    if (!info.found) {
        emit failed("В Open Library ничего не найдено");
    } else {
        emit infoReady(info);
    }
}

// Ответ сервиса выглядит так:
// {"docs":[{"title":"...","author_name":["..."],"first_publish_year":1869}]}
BookInfo BookInfoService::parse(const QByteArray& json)
{
    BookInfo info;

    QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject()) {
        return info;
    }
    QJsonArray docs = doc.object()["docs"].toArray();
    if (docs.isEmpty()) {
        return info;
    }

    QJsonObject first = docs.at(0).toObject();
    info.title = first["title"].toString();
    info.year = first["first_publish_year"].toInt();

    QJsonArray authors = first["author_name"].toArray();
    if (!authors.isEmpty()) {
        info.author = authors.at(0).toString();
    }

    info.found = !info.title.isEmpty();
    return info;
}
