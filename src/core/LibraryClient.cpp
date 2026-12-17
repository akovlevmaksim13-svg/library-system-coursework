#include "LibraryClient.h"

#include <QJsonDocument>

LibraryClient::LibraryClient(QObject* parent) : QObject(parent)
{
    m_socket = new QTcpSocket(this);

    // Сигналы сокета «пробрасываем» наружу как свои сигналы
    connect(m_socket, &QTcpSocket::connected, this, &LibraryClient::connected);
    connect(m_socket, &QTcpSocket::disconnected, this, &LibraryClient::disconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &LibraryClient::onReadyRead);
    connect(m_socket, &QAbstractSocket::errorOccurred, this, &LibraryClient::onSocketError);
}

void LibraryClient::connectToServer(const QString& host, quint16 port)
{
    m_socket->abort();                  // закрыть прежнее соединение, если было
    m_socket->connectToHost(host, port);
}

bool LibraryClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void LibraryClient::sendRequest(const QJsonObject& request)
{
    if (!isConnected()) {
        emit connectionError("Нет соединения с сервером");
        return;
    }
    // Запрос - одна строка JSON, заканчивающаяся символом '\n'
    m_socket->write(QJsonDocument(request).toJson(QJsonDocument::Compact) + "\n");
}

void LibraryClient::onReadyRead()
{
    while (m_socket->canReadLine()) {
        QByteArray line = m_socket->readLine();
        QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isObject()) {
            emit responseReceived(doc.object());
        }
    }
}

void LibraryClient::onSocketError()
{
    emit connectionError(m_socket->errorString());
}
