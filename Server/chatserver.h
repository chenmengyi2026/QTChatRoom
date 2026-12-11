#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QMutex>
#include <QSemaphore>
#include <QStringList>
#include <QTcpServer>

class ClientTask;
class QThreadPool;

class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool startServer(quint16 port, int poolSize);
    void stopServer();

    int onlineCount() const { return m_names.size(); }
    int poolSize() const;
    int activeThreads() const;

signals:
    void logLine(const QString &text);
    void usersChanged(const QStringList &users);
    void stateChanged(bool running);
    void statsChanged();

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onLoginRequested(ClientTask *task, const QString &name);
    void onChatReceived(ClientTask *task, const QString &text);
    void onPrivateReceived(ClientTask *task, const QString &target, const QString &text);
    void onClientGone(ClientTask *task);

private:
    QString nameOf(ClientTask *task) const;
    QStringList userList() const;
    QByteArray userListPacket() const;
    void broadcast(const QByteArray &payload, ClientTask *except = nullptr);
    void announce(const QString &text, ClientTask *except = nullptr);

    QThreadPool *m_pool;
    QHash<ClientTask *, QString> m_names;
    QSemaphore m_slots;
    mutable QMutex m_mutex;
    bool m_running;
};

#endif
