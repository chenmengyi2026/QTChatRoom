#include "chatclient.h"

#include "chatprotocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_port(Chat::DefaultPort)
    , m_loggedIn(false)
    , m_manualClose(false)
{
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onSocketError);
#else
    connect(m_socket, static_cast<void (QTcpSocket::*)(QAbstractSocket::SocketError)>(&QTcpSocket::error),
            this, &ChatClient::onSocketError);
#endif
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &name)
{
    m_host = host;
    m_port = port;
    m_name = name;
    m_loggedIn = false;
    m_manualClose = false;
    m_buffer.clear();
    m_socket->abort();
    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_manualClose = true;
        m_socket->write(Chat::pack(QJsonObject{{"type", "logout"}}));
        m_socket->flush();
        m_socket->disconnectFromHost();
    }
    m_loggedIn = false;
}

void ChatClient::sendChat(const QString &text)
{
    if (!m_loggedIn || text.trimmed().isEmpty())
        return;
    m_socket->write(Chat::pack(QJsonObject{{"type", "chat"}, {"text", text}}));
}

void ChatClient::sendPrivate(const QString &to, const QString &text)
{
    if (!m_loggedIn || text.trimmed().isEmpty())
        return;
    m_socket->write(Chat::pack(QJsonObject{{"type", "private"},
                                           {"to", to},
                                           {"text", text}}));
}

void ChatClient::onConnected()
{
    m_socket->write(Chat::pack(QJsonObject{{"type", "login"}, {"name", m_name}}));
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    int pos = m_buffer.indexOf('\n');
    while (pos >= 0) {
        QByteArray line = m_buffer.left(pos).trimmed();
        m_buffer.remove(0, pos + 1);
        if (!line.isEmpty())
            handlePacket(line);
        pos = m_buffer.indexOf('\n');
    }
}

void ChatClient::handlePacket(const QByteArray &line)
{
    QJsonDocument doc = QJsonDocument::fromJson(line);
    if (!doc.isObject())
        return;

    QJsonObject obj = doc.object();
    const QString type = obj.value("type").toString();

    if (type == "login_ok") {
        m_loggedIn = true;
        m_name = obj.value("name").toString();
        QStringList users;
        for (const QJsonValue &value : obj.value("users").toArray())
            users.append(value.toString());
        emit loginAccepted(users);
    } else if (type == "login_fail") {
        emit loginRejected(obj.value("reason").toString());
    } else if (type == "users") {
        QStringList list;
        for (const QJsonValue &value : obj.value("users").toArray())
            list.append(value.toString());
        emit usersUpdated(list);
    } else if (type == "chat") {
        emit chatArrived(obj.value("from").toString(),
                         obj.value("text").toString(),
                         obj.value("time").toString());
    } else if (type == "private") {
        emit privateArrived(obj.value("from").toString(),
                            obj.value("to").toString(),
                            obj.value("text").toString(),
                            obj.value("time").toString());
    } else if (type == "system") {
        emit systemArrived(obj.value("text").toString());
    } else if (type == "error") {
        emit systemArrived(obj.value("text").toString());
    }
}

void ChatClient::onDisconnected()
{
    const bool wasOnline = m_loggedIn;
    m_loggedIn = false;
    if (m_manualClose) {
        m_manualClose = false;
        emit closedByPeer(QString());
        return;
    }
    if (wasOnline)
        emit closedByPeer("与服务器的连接已断开");
}

void ChatClient::onSocketError(QAbstractSocket::SocketError error)
{
    if (error == QAbstractSocket::RemoteHostClosedError)
        return;

    m_loggedIn = false;
    QString reason;
    switch (error) {
    case QAbstractSocket::ConnectionRefusedError:
        reason = QString("无法连接到 %1:%2，请确认服务器已启动").arg(m_host).arg(m_port);
        break;
    case QAbstractSocket::HostNotFoundError:
        reason = QString("找不到主机 %1").arg(m_host);
        break;
    default:
        reason = m_socket->errorString();
        break;
    }
    emit failed(reason);
}
