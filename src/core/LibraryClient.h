#pragma once

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTcpSocket>

// Сетевая часть клиента: отправляет запросы серверу и принимает ответы.
class LibraryClient : public QObject {
    Q_OBJECT
public:
    explicit LibraryClient(QObject* parent = nullptr);

    void connectToServer(const QString& host, quint16 port);
    void sendRequest(const QJsonObject& request);
    bool isConnected() const;

signals:
    void connected();                                   // соединение установлено
    void disconnected();                                // соединение разорвано
    void responseReceived(const QJsonObject& response); // пришёл ответ сервера
    void connectionError(const QString& message);       // ошибка сети

private slots:
    void onReadyRead();
    void onSocketError();

private:
    QTcpSocket* m_socket;
};
