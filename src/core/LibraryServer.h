#pragma once

#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QTcpServer>

#include "CommandHandler.h"
#include "LibraryManager.h"

// TCP-сервер: принимает подключения клиентов, читает запросы (одна строка = один
// JSON-запрос), передаёт их в CommandHandler и отправляет ответ.
class LibraryServer : public QObject {
    Q_OBJECT
public:
    explicit LibraryServer(LibraryManager* manager, QObject* parent = nullptr);

    bool start(quint16 port);                       // начать слушать порт
    quint16 port() const;                           // фактический порт
    void setFileName(const QString& fileName) { m_fileName = fileName; }

signals:
    void logMessage(const QString& text);           // сообщение для журнала сервера

private slots:
    void onNewConnection();         // подключился новый клиент
    void onReadyRead();             // от клиента пришли данные
    void onClientDisconnected();    // клиент отключился

private:
    QTcpServer* m_server;
    LibraryManager* m_manager;
    CommandHandler m_handler;
    QString m_fileName;             // файл для сохранения данных (может быть пустым)
};
