#include "LibraryServer.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>

#include "Storage.h"

LibraryServer::LibraryServer(LibraryManager* manager, QObject* parent)
    : QObject(parent), m_manager(manager), m_handler(manager)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &LibraryServer::onNewConnection);
}

bool LibraryServer::start(quint16 port)
{
    return m_server->listen(QHostAddress::LocalHost, port);
}

quint16 LibraryServer::port() const
{
    return m_server->serverPort();
}

void LibraryServer::onNewConnection()
{
    QTcpSocket* socket = m_server->nextPendingConnection();
    emit logMessage("Клиент подключился");
    connect(socket, &QTcpSocket::readyRead, this, &LibraryServer::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &LibraryServer::onClientDisconnected);
}

void LibraryServer::onReadyRead()
{
    // sender() - объект, приславший сигнал (то есть сокет клиента)
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket == nullptr) {
        return;
    }

    // Каждый запрос занимает одну строку; читаем, пока есть целые строки
    while (socket->canReadLine()) {
        QByteArray line = socket->readLine();
        QJsonDocument doc = QJsonDocument::fromJson(line);

        QJsonObject response;
        if (!doc.isObject()) {
            response["ok"] = false;
            response["error"] = "Некорректное сообщение";
            emit logMessage("Получено некорректное сообщение");
        } else {
            QJsonObject request = doc.object();
            response = m_handler.handle(request);

            // Если данные изменились - сохраняем их в файл
            QString action = request["action"].toString();
            bool ok = response["ok"].toBool();
            if (ok && action != "getAll" && !m_fileName.isEmpty()) {
                Storage::save(*m_manager, m_fileName);
            }

            // Запись в журнал (обычные запросы getAll не выводим, чтобы не засорять экран)
            if (!ok) {
                emit logMessage("Команда " + action + ": ошибка - " + response["error"].toString());
            } else if (action != "getAll") {
                emit logMessage("Команда " + action + ": выполнена");
            }
        }

        // Ответ - тоже одна строка JSON
        socket->write(QJsonDocument(response).toJson(QJsonDocument::Compact) + "\n");
    }
}

void LibraryServer::onClientDisconnected()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket != nullptr) {
        emit logMessage("Клиент отключился");
        socket->deleteLater();
    }
}
