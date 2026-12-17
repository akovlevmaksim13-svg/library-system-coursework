#pragma once

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>

// Сведения о книге, полученные из внешнего сервиса
struct BookInfo {
    QString title;
    QString author;
    int year = 0;
    bool found = false;     // удалось ли что-то найти
};

// Запрос сведений о книге во внешнем API Open Library (протокол HTTPS, ответ в JSON)
class BookInfoService : public QObject {
    Q_OBJECT
public:
    explicit BookInfoService(QObject* parent = nullptr);

    void search(const QString& title);                  // отправить запрос
    static BookInfo parse(const QByteArray& json);      // разобрать ответ сервиса

signals:
    void infoReady(const BookInfo& info);               // сведения получены
    void failed(const QString& message);                // ошибка или ничего не найдено

private slots:
    void onFinished(QNetworkReply* reply);

private:
    QNetworkAccessManager* m_manager;
};
