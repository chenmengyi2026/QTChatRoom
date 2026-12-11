#include "chatserver.h"

#include "chatprotocol.h"
#include "clienttask.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QThreadPool>
#include <QTcpSocket>
#include <QTime>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
    , m_pool(new QThreadPool(this))
    , m_slots(Chat::MaxClients)
    , m_running(false)
{
    setMaxPendingConnections(128);
}

ChatServer::~ChatServer()
{
    stopServer();
}

bool ChatServer::startServer(quint16 port, int poolSize)
{
    if (m_running)
        return true;

    m_pool->setMaxThreadCount(poolSize);
    if (!listen(QHostAddress::Any, port)) {
        emit logLine(QString("[错误] 监听失败：%1").arg(errorString()));
        return false;
    }

    m_running = true;
    emit logLine(QString("[启动] 服务器开始监听 %1:%2，线程池上限 %3")
                     .arg(serverAddress().toString()).arg(serverPort()).arg(poolSize));
    emit stateChanged(true);
    emit statsChanged();
    return true;
}

void ChatServer::stopServer()
{
    if (!m_running)
        return;

    m_running = false;
    close();

    const QList<ClientTask *> tasks = m_names.keys();
    for (ClientTask *task : tasks) {
        task->deliver(Chat::pack(QJsonObject{{"type", "system"},
                                             {"text", "服务器已关闭"}}));
        task->closeConnection();
        task->deleteLater();
    }
    m_names.clear();
    m_slots.release(tasks.size());

    emit logLine(QString("[停止] 服务器已停止监听，断开 %1 个客户端").arg(tasks.size()));
    emit usersChanged(QStringList());
    emit stateChanged(false);
    emit statsChanged();
}

int ChatServer::poolSize() const
{
    return m_pool->maxThreadCount();
}

int ChatServer::activeThreads() const
{
    return m_pool->activeThreadCount();
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    if (!m_running) {
        QTcpSocket socket;
        socket.setSocketDescriptor(socketDescriptor);
        socket.abort();
        return;
    }

    if (!m_slots.tryAcquire(1)) {
        QTcpSocket socket;
        socket.setSocketDescriptor(socketDescriptor);
        socket.abort();
        emit logLine(QString("[拒绝] 并发连接已达上限 %1").arg(Chat::MaxClients));
        return;
    }

    ClientTask *task = new ClientTask(socketDescriptor);
    connect(task, &ClientTask::loginRequested, this, &ChatServer::onLoginRequested);
    connect(task, &ClientTask::chatReceived, this, &ChatServer::onChatReceived);
    connect(task, &ClientTask::privateReceived, this, &ChatServer::onPrivateReceived);
    connect(task, &ClientTask::clientGone, this, &ChatServer::onClientGone);
    connect(task, &ClientTask::logLine, this, &ChatServer::logLine);

    m_pool->start(task);
    emit logLine(QString("[接入] 新连接 fd=%1，已提交到线程池").arg(socketDescriptor));
    emit statsChanged();
}

QString ChatServer::nameOf(ClientTask *task) const
{
    return m_names.value(task);
}

QStringList ChatServer::userList() const
{
    QStringList names = m_names.values();
    names.sort(Qt::CaseInsensitive);
    return names;
}

QByteArray ChatServer::userListPacket() const
{
    QJsonArray array;
    const QStringList names = userList();
    for (const QString &name : names)
        array.append(name);
    return Chat::pack(QJsonObject{{"type", "users"}, {"users", array}, {"count", names.size()}});
}

void ChatServer::broadcast(const QByteArray &payload, ClientTask *except)
{
    int delivered = 0;
    for (auto it = m_names.constBegin(); it != m_names.constEnd(); ++it) {
        if (it.key() == except)
            continue;
        it.key()->deliver(payload);
        ++delivered;
    }
    if (delivered > 0 && payload.contains("\"chat\""))
        emit logLine(QString("[广播] 消息已投递给 %1 个客户端").arg(delivered));
}

void ChatServer::announce(const QString &text, ClientTask *except)
{
    broadcast(Chat::pack(QJsonObject{{"type", "system"}, {"text", text}}), except);
}

void ChatServer::onLoginRequested(ClientTask *task, const QString &name)
{
    const QString trimmed = name.simplified();
    if (trimmed.isEmpty() || trimmed.size() > 12) {
        task->deliver(Chat::pack(QJsonObject{{"type", "login_fail"},
                                             {"reason", "昵称长度需为 1 到 12 个字符"}}));
        task->closeConnection();
        emit logLine("[校验] 昵称不合法，拒绝登录");
        return;
    }
    if (m_names.values().contains(trimmed)) {
        task->deliver(Chat::pack(QJsonObject{{"type", "login_fail"},
                                             {"reason", "该昵称已在聊天室中"}}));
        task->closeConnection();
        emit logLine(QString("[校验] 昵称 %1 重复，拒绝登录").arg(trimmed));
        return;
    }

    m_names.insert(task, trimmed);
    task->deliver(Chat::pack(QJsonObject{{"type", "login_ok"},
                                         {"name", trimmed},
                                         {"users", QJsonArray::fromStringList(userList())}}));
    emit logLine(QString("[上线] %1 进入聊天室，当前在线 %2 人").arg(trimmed).arg(m_names.size()));

    announce(QString("%1 加入了聊天室").arg(trimmed), task);
    broadcast(userListPacket());
    emit usersChanged(userList());
    emit statsChanged();
}

void ChatServer::onChatReceived(ClientTask *task, const QString &text)
{
    const QString from = nameOf(task);
    if (from.isEmpty() || text.trimmed().isEmpty())
        return;

    const QString time = QTime::currentTime().toString("HH:mm:ss");
    broadcast(Chat::pack(QJsonObject{{"type", "chat"},
                                     {"from", from},
                                     {"text", text},
                                     {"time", time}}));
    emit logLine(QString("[消息] %1 广播：%2").arg(from, text.left(40)));
}

void ChatServer::onPrivateReceived(ClientTask *task, const QString &target, const QString &text)
{
    const QString from = nameOf(task);
    if (from.isEmpty() || text.trimmed().isEmpty())
        return;

    ClientTask *receiver = nullptr;
    for (auto it = m_names.constBegin(); it != m_names.constEnd(); ++it) {
        if (it.value() == target) {
            receiver = it.key();
            break;
        }
    }

    if (!receiver) {
        task->deliver(Chat::pack(QJsonObject{{"type", "error"},
                                             {"text", QString("用户 %1 不在线").arg(target)}}));
        emit logLine(QString("[私聊] %1 发送失败，目标 %2 不存在").arg(from, target));
        return;
    }

    const QString time = QTime::currentTime().toString("HH:mm:ss");
    const QByteArray payload = Chat::pack(QJsonObject{{"type", "private"},
                                                      {"from", from},
                                                      {"to", target},
                                                      {"text", text},
                                                      {"time", time}});
    receiver->deliver(payload);
    if (receiver != task)
        task->deliver(payload);
    emit logLine(QString("[私聊] %1 → %2 已由服务器中转").arg(from, target));
}

void ChatServer::onClientGone(ClientTask *task)
{
    const QString name = m_names.take(task);
    m_slots.release(1);

    if (!name.isEmpty()) {
        emit logLine(QString("[下线] %1 断开连接，剩余在线 %2 人").arg(name).arg(m_names.size()));
        announce(QString("%1 离开了聊天室").arg(name));
        broadcast(userListPacket());
        emit usersChanged(userList());
    } else {
        emit logLine("[断开] 未登录的连接已关闭");
    }

    task->deleteLater();
    emit statsChanged();
}
