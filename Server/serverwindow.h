#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class ChatServer;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTextEdit;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

private slots:
    void startServer();
    void stopServer();
    void appendLog(const QString &text);
    void refreshUsers(const QStringList &users);
    void refreshState(bool running);
    void refreshStats();

private:
    QWidget *buildHeader();
    QWidget *buildControlCard();
    QWidget *buildUserCard();
    QWidget *buildLogCard();

    ChatServer *m_server;
    QSpinBox *m_portBox;
    QSpinBox *m_poolBox;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QLabel *m_stateLabel;
    QLabel *m_countLabel;
    QLabel *m_footerLabel;
    QListWidget *m_userList;
    QTextEdit *m_logView;
};

#endif
