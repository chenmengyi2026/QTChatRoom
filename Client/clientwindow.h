#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>

class ChatClient;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QMessageBox;
class QPushButton;
class QScrollArea;
class QSpinBox;
class QVBoxLayout;

class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void doConnect();
    void doDisconnect();
    void sendCurrent();
    void onLoginAccepted(const QStringList &users);
    void onLoginRejected(const QString &reason);
    void onUsersUpdated(const QStringList &users);
    void onChat(const QString &from, const QString &text, const QString &time);
    void onPrivate(const QString &from, const QString &to, const QString &text, const QString &time);
    void onSystem(const QString &text);
    void onClosed(const QString &reason);
    void onFailed(const QString &reason);
    void pickPrivateTarget();

private:
    QWidget *buildHeader();
    QWidget *buildConnectCard();
    QWidget *buildMemberCard();
    QWidget *buildChatCard();
    QWidget *buildInputRow(QWidget *parent);

    void appendBubble(const QString &name, const QString &text, const QString &time,
                      bool mine, bool isPrivate);
    QLabel *appendSystem(const QString &text);
    void refreshMembers(const QStringList &users);
    void setOnlineUi(bool online);
    void resetUi();
    void scrollToBottom();
    void showTip(const QString &title, const QString &text);

    ChatClient *m_client;
    QLineEdit *m_nameEdit;
    QLineEdit *m_hostEdit;
    QSpinBox *m_portBox;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QLabel *m_statusLabel;
    QLabel *m_memberCount;
    QLabel *m_footerLabel;
    QLabel *m_targetHint;
    QListWidget *m_memberList;
    QScrollArea *m_scroll;
    QWidget *m_chatHost;
    QVBoxLayout *m_chatLayout;
    QComboBox *m_targetBox;
    QLineEdit *m_input;
    QPushButton *m_sendButton;
    QString m_me;
    QLabel *m_placeholder;
    QMessageBox *m_tip;
};

#endif
