#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QAbstractSocket>
#include <QByteArray>
#include <QObject>
#include <QStringList>

class QTcpSocket;

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port, const QString &name);
    void disconnectFromServer();
    void sendChat(const QString &text);
    void sendPrivate(const QString &to, const QString &text);

    bool isOnline() const { return m_loggedIn; }
    QString name() const { return m_name; }

signals:
    void loginAccepted(const QStringList &users);
    void loginRejected(const QString &reason);
    void usersUpdated(const QStringList &users);
    void chatArrived(const QString &from, const QString &text, const QString &time);
    void privateArrived(const QString &from, const QString &to, const QString &text, const QString &time);
    void systemArrived(const QString &text);
    void closedByPeer(const QString &reason);
    void failed(const QString &reason);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void handlePacket(const QByteArray &line);

    QTcpSocket *m_socket;
    QByteArray m_buffer;
    QString m_host;
    QString m_name;
    quint16 m_port;
    bool m_loggedIn;
    bool m_manualClose;
};

#endif
