#include "clienttask.h"

#include "chatprotocol.h"

#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QThread>

ClientTask::ClientTask(qintptr descriptor, QObject *parent)
    : QObject(parent)
    , m_descriptor(descriptor)
    , m_socket(nullptr)
    , m_loop(nullptr)
{
    setAutoDelete(false);
}

ClientTask::~ClientTask()
{
}

void ClientTask::run()
{
    m_socket = new QTcpSocket();
    if (!m_socket->setSocketDescriptor(m_descriptor)) {
        emit logLine(QString("[错误] 套接字初始化失败 fd=%1").arg(m_descriptor));
        delete m_socket;
        m_socket = nullptr;
        emit clientGone(this);
        return;
    }

    m_loop = new QEventLoop();
    connect(m_socket, &QTcpSocket::readyRead, m_socket, [this]() {
        m_buffer.append(m_socket->readAll());
        int pos = m_buffer.indexOf('\n');
        while (pos >= 0) {
            QByteArray line = m_buffer.left(pos).trimmed();
            m_buffer.remove(0, pos + 1);
            if (!line.isEmpty())
                handlePacket(line);
            pos = m_buffer.indexOf('\n');
        }
    });
    connect(m_socket, &QTcpSocket::disconnected, m_socket, [this]() {
        if (m_loop)
            m_loop->quit();
    });

    emit logLine(QString("[线程] fd=%1 由工作线程处理").arg(m_descriptor));
    m_loop->exec();

    m_socket->disconnect(this);
    m_socket->abort();
    delete m_socket;
    m_socket = nullptr;
    delete m_loop;
    m_loop = nullptr;

    emit clientGone(this);
}

void ClientTask::handlePacket(const QByteArray &line)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(line, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        emit logLine(QString("[警告] fd=%1 收到非法数据包").arg(m_descriptor));
        return;
    }

    QJsonObject obj = doc.object();
    const QString type = obj.value("type").toString();
    if (type == "login") {
        emit loginRequested(this, obj.value("name").toString());
    } else if (type == "chat") {
        emit chatReceived(this, obj.value("text").toString());
    } else if (type == "private") {
        emit privateReceived(this, obj.value("to").toString(), obj.value("text").toString());
    } else if (type == "logout") {
        closeConnection();
    } else {
        emit logLine(QString("[警告] fd=%1 未知消息类型 %2").arg(m_descriptor).arg(type));
    }
}

void ClientTask::deliver(const QByteArray &payload)
{
    QTcpSocket *socket = m_socket;
    if (!socket)
        return;
    QMetaObject::invokeMethod(socket, [socket, payload]() {
        if (socket->state() == QAbstractSocket::ConnectedState)
            socket->write(payload);
    }, Qt::QueuedConnection);
}

void ClientTask::closeConnection()
{
    QTcpSocket *socket = m_socket;
    if (!socket)
        return;
    QMetaObject::invokeMethod(socket, [socket]() {
        socket->disconnectFromHost();
    }, Qt::QueuedConnection);
}
