#include "serverwindow.h"

#include "chatserver.h"

#include <QDateTime>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTextEdit>
#include <QTime>
#include <QVBoxLayout>

namespace {

QPixmap makeAvatar(const QString &name, int size = 26)
{
    static const QColor palette[] = {
        QColor("#3F7FBF"), QColor("#4C8CC9"), QColor("#6E9BC9"),
        QColor("#2B6CB8"), QColor("#5578A8"), QColor("#1B4B8F")
    };
    int index = 0;
    for (const QChar &ch : name)
        index = (index + ch.unicode()) % 6;

    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(palette[index]);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(0, 0, size, size);
    painter.setPen(QColor("#FFFFFF"));
    QFont font = painter.font();
    font.setPointSizeF(size * 0.36);
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(QRect(0, 0, size, size), Qt::AlignCenter, name.left(1).toUpper());
    return pixmap;
}

QLabel *makeCardTitle(const QString &title, const QString &dotColor)
{
    QLabel *label = new QLabel(QString("<span style='color:%1;'>●</span>  %2").arg(dotColor, title));
    label->setObjectName("cardTitle");
    return label;
}

}

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
    , m_server(new ChatServer(this))
{
    setObjectName("root");
    setWindowTitle("陈猛亿的聊天室 - 服务端");
    resize(1040, 720);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildHeader());

    QVBoxLayout *body = new QVBoxLayout;
    body->setContentsMargins(18, 14, 18, 10);
    body->setSpacing(12);
    body->addWidget(buildControlCard());

    QHBoxLayout *columns = new QHBoxLayout;
    columns->setSpacing(12);
    columns->addWidget(buildUserCard(), 4);
    columns->addWidget(buildLogCard(), 9);
    body->addLayout(columns, 1);
    root->addLayout(body, 1);

    m_footerLabel = new QLabel(this);
    m_footerLabel->setObjectName("footer");
    m_footerLabel->setContentsMargins(22, 0, 22, 10);
    root->addWidget(m_footerLabel);

    setStyleSheet(R"(
        QWidget { font-family:"Microsoft YaHei"; font-size:10pt; color:#22303F; }
        #root { background:#F2F5FA; }
        #header { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #FFFFFF, stop:0.5 #F5F8FD, stop:1 #E8EFF9); }
        #title { font-size:17pt; font-weight:bold; color:#123E7C; }
        #subtitle { font-size:9pt; color:#6E7E96; }
        #card { background:#FFFFFF; border:1px solid #DCE4EF; border-radius:12px; }
        #cardTitle { font-size:10.5pt; font-weight:bold; color:#1B4B8F; }
        #stateOn { background:#E7F0FD; color:#2C7A6B; border-radius:13px; padding:5px 16px; font-weight:bold; }
        #stateOff { background:#EDF1F7; color:#123E7C; border-radius:13px; padding:5px 16px; font-weight:bold; }
        QPushButton#primary { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #2F74C0, stop:1 #2B6CB8);
            color:#FFFFFF; border:none; border-radius:15px; padding:7px 24px; font-weight:bold; }
        QPushButton#primary:hover { background:#23599B; }
        QPushButton#mint { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #4C86C4, stop:1 #3E77B5);
            color:#FFFFFF; border:none; border-radius:15px; padding:7px 22px; font-weight:bold; }
        QPushButton#mint:hover { background:#3E77B5; }
        QPushButton#ghost { background:#F3F7FD; color:#1B4B8F; border:1px solid #C9D9EE;
            border-radius:15px; padding:6px 18px; }
        QPushButton#ghost:hover { background:#E7EFFA; }
        QPushButton:disabled { background:#EDF0F5; color:#A9B4C4; border:none; }
        QPushButton#primary:disabled { background:#E3EAF5; color:#A9B4C4; }
        QPushButton#mint:disabled { background:#E6EDF7; color:#A9B4C4; }
        QPushButton#ghost:disabled { background:#F6F8FC; color:#AEB9C9; border:1px solid #E1E8F2; }
        QSpinBox { background:#FFFFFF; border:1px solid #D5DEEC; border-radius:9px; padding:5px 8px; min-width:74px; }
        QSpinBox:focus { border:1px solid #2B6CB8; background:#FFFFFF; }
        QSpinBox::up-button, QSpinBox::down-button { width:0px; border:none; }
        QListWidget#users { border:none; background:transparent; }
        QListWidget#users::item { padding:6px 8px; border-radius:9px; }
        QListWidget#users::item:selected { background:#E7EFFA; color:#1B4B8F; }
        QTextEdit#log { border:none; background:#FFFFFF; border-radius:9px;
            font-family:Consolas,"Microsoft YaHei"; font-size:9pt; color:#3A4A5E; }
        QLabel#footer { color:#8C97A8; font-size:9pt; }
        QLabel#tick { color:#8C97A8; font-size:9pt; }
        QScrollBar:vertical { width:8px; background:transparent; }
        QScrollBar::handle:vertical { background:#CBD7E6; border-radius:4px; min-height:24px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0px; }
    )");

    connect(m_server, &ChatServer::logLine, this, &ServerWindow::appendLog);
    connect(m_server, &ChatServer::usersChanged, this, &ServerWindow::refreshUsers);
    connect(m_server, &ChatServer::stateChanged, this, &ServerWindow::refreshState);
    connect(m_server, &ChatServer::statsChanged, this, &ServerWindow::refreshStats);

    refreshUsers(QStringList());
    refreshState(false);
    appendLog("[就绪] 客户端与服务端均为独立进程，点击“启动服务”开始监听");
}

QWidget *ServerWindow::buildHeader()
{
    QWidget *header = new QWidget(this);
    header->setObjectName("header");
    header->setFixedHeight(92);

    QHBoxLayout *layout = new QHBoxLayout(header);
    layout->setContentsMargins(24, 16, 24, 16);

    QVBoxLayout *texts = new QVBoxLayout;
    texts->setSpacing(2);
    QLabel *title = new QLabel("陈猛亿的聊天室 · 服务端", header);
    title->setObjectName("title");
    QLabel *subtitle = new QLabel("QTcpServer + QThreadPool    JSON 文本协议    1 连接 1 工作线程", header);
    subtitle->setObjectName("subtitle");
    texts->addWidget(title);
    texts->addWidget(subtitle);
    layout->addLayout(texts);
    layout->addStretch();

    m_stateLabel = new QLabel("●  未启动", header);
    m_stateLabel->setObjectName("stateOff");
    layout->addWidget(m_stateLabel);
    return header;
}

QWidget *ServerWindow::buildControlCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(18, 12, 18, 12);
    layout->setSpacing(10);

    QLabel *label = new QLabel("监听端口", card);
    label->setObjectName("tick");
    m_portBox = new QSpinBox(card);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);

    QLabel *poolLabel = new QLabel("线程池上限", card);
    poolLabel->setObjectName("tick");
    m_poolBox = new QSpinBox(card);
    m_poolBox->setRange(2, 64);
    m_poolBox->setValue(16);

    m_startButton = new QPushButton("启动服务", card);
    m_startButton->setObjectName("primary");
    m_startButton->setCursor(Qt::PointingHandCursor);
    m_stopButton = new QPushButton("停止服务", card);
    m_stopButton->setObjectName("mint");
    m_stopButton->setCursor(Qt::PointingHandCursor);
    QPushButton *clearButton = new QPushButton("清空日志", card);
    clearButton->setObjectName("ghost");
    clearButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(label);
    layout->addWidget(m_portBox);
    layout->addSpacing(6);
    layout->addWidget(poolLabel);
    layout->addWidget(m_poolBox);
    layout->addSpacing(10);
    layout->addWidget(m_startButton);
    layout->addWidget(m_stopButton);
    layout->addStretch();
    layout->addWidget(clearButton);

    connect(m_startButton, &QPushButton::clicked, this, &ServerWindow::startServer);
    connect(m_stopButton, &QPushButton::clicked, this, &ServerWindow::stopServer);
    connect(clearButton, &QPushButton::clicked, this, [this]() {
        if (m_logView)
            m_logView->clear();
    });
    return card;
}

QWidget *ServerWindow::buildUserCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 14);
    layout->setSpacing(8);

    QHBoxLayout *head = new QHBoxLayout;
    head->addWidget(makeCardTitle("在线成员", "#4C8CC9"));
    head->addStretch();
    m_countLabel = new QLabel("0 人", card);
    m_countLabel->setObjectName("tick");
    head->addWidget(m_countLabel);
    layout->addLayout(head);

    m_userList = new QListWidget(card);
    m_userList->setObjectName("users");
    m_userList->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_userList, 1);
    return card;
}

QWidget *ServerWindow::buildLogCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 14);
    layout->setSpacing(8);

    QHBoxLayout *head = new QHBoxLayout;
    head->addWidget(makeCardTitle("服务器运行日志", "#6E9BC9"));
    head->addStretch();
    QLabel *tick = new QLabel("线程安全队列输出", card);
    tick->setObjectName("tick");
    head->addWidget(tick);
    layout->addLayout(head);

    m_logView = new QTextEdit(card);
    m_logView->setObjectName("log");
    m_logView->setReadOnly(true);
    m_logView->setLineWrapMode(QTextEdit::NoWrap);
    layout->addWidget(m_logView, 1);
    return card;
}

void ServerWindow::startServer()
{
    if (m_server->startServer(static_cast<quint16>(m_portBox->value()), m_poolBox->value())) {
        m_startButton->setEnabled(false);
        m_stopButton->setEnabled(true);
        m_portBox->setEnabled(false);
        m_poolBox->setEnabled(false);
    }
}

void ServerWindow::stopServer()
{
    m_server->stopServer();
    m_startButton->setEnabled(true);
    m_stopButton->setEnabled(false);
    m_portBox->setEnabled(true);
    m_poolBox->setEnabled(true);
}

void ServerWindow::appendLog(const QString &text)
{
    QString color = "#3A4A5E";
    if (text.contains("[上线]")) color = "#2C7A6B";
    else if (text.contains("[下线]") || text.contains("[断开]")) color = "#123E7C";
    else if (text.contains("[私聊]")) color = "#4C6EA8";
    else if (text.contains("[广播]") || text.contains("[消息]")) color = "#2B6CB8";
    else if (text.contains("[启动]") || text.contains("[停止]")) color = "#123E7C";
    else if (text.contains("[警告]") || text.contains("[错误]") || text.contains("[拒绝]")) color = "#B26B3F";

    QString escaped = text;
    escaped.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;");
    const QString time = QTime::currentTime().toString("HH:mm:ss");
    m_logView->append(QString("<span style='color:#9AA6B6;'>%1</span>  "
                              "<span style='color:%2;'>%3</span>").arg(time, color, escaped));
}

void ServerWindow::refreshUsers(const QStringList &users)
{
    m_userList->clear();
    for (const QString &name : users) {
        QListWidgetItem *item = new QListWidgetItem(makeAvatar(name), name, m_userList);
        item->setSizeHint(QSize(0, 34));
    }
    m_countLabel->setText(QString("%1 人").arg(users.size()));
    refreshStats();
}

void ServerWindow::refreshState(bool running)
{
    m_stateLabel->setText(running ? "●  监听中" : "●  未启动");
    m_stateLabel->setObjectName(running ? "stateOn" : "stateOff");
    m_stateLabel->style()->unpolish(m_stateLabel);
    m_stateLabel->style()->polish(m_stateLabel);
    refreshStats();
}

void ServerWindow::refreshStats()
{
    const QString state = m_server->isListening()
                              ? QString("监听 0.0.0.0:%1").arg(m_server->serverPort())
                              : QString("未监听");
    m_footerLabel->setText(QString("在线 %1 人    |    %2    |    工作线程 %3 / %4    |    Qt %5")
                               .arg(m_server->onlineCount())
                               .arg(state)
                               .arg(m_server->activeThreads())
                               .arg(m_server->poolSize())
                               .arg(QT_VERSION_STR));
}
