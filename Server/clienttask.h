#ifndef CLIENTTASK_H
#define CLIENTTASK_H

#include <QByteArray>
#include <QObject>
#include <QRunnable>
#include <QString>

class QEventLoop;
class QTcpSocket;

class ClientTask : public QObject, public QRunnable
{
    Q_OBJECT
public:
    explicit ClientTask(qintptr descriptor, QObject *parent = nullptr);
    ~ClientTask() override;

    void run() override;

    void deliver(const QByteArray &payload);
    void closeConnection();

signals:
    void loginRequested(ClientTask *task, const QString &name);
    void chatReceived(ClientTask *task, const QString &text);
    void privateReceived(ClientTask *task, const QString &target, const QString &text);
    void clientGone(ClientTask *task);
    void logLine(const QString &text);

private:
    void handlePacket(const QByteArray &line);

    qintptr m_descriptor;
    QTcpSocket *m_socket;
    QEventLoop *m_loop;
    QByteArray m_buffer;
};

#endif
