#include "clientwindow.h"

#include "chatclient.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QPixmap makeAvatar(const QString &name, int size = 28)
{
    static const QColor palette[] = {
        QColor("#F7A8C4"), QColor("#9FD8C4"), QColor("#A8C8F0"),
        QColor("#F6C98E"), QColor("#C6B4EC"), QColor("#EFAD9C")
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

}

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
    , m_client(new ChatClient(this))
    , m_placeholder(nullptr)
    , m_tip(nullptr)
{
    setObjectName("root");
    setWindowTitle("陈猛亿的聊天室 - 客户端");
    resize(1120, 760);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildHeader());

    QVBoxLayout *body = new QVBoxLayout;
    body->setContentsMargins(18, 14, 18, 8);
    body->setSpacing(12);
    body->addWidget(buildConnectCard());

    QHBoxLayout *columns = new QHBoxLayout;
    columns->setSpacing(12);
    columns->addWidget(buildMemberCard(), 3);
    columns->addWidget(buildChatCard(), 8);
    body->addLayout(columns, 1);
    root->addLayout(body, 1);

    m_footerLabel = new QLabel("未连接服务器", this);
    m_footerLabel->setObjectName("footer");
    m_footerLabel->setContentsMargins(22, 0, 22, 8);
    root->addWidget(m_footerLabel);

    setStyleSheet(R"(
        QWidget { font-family:"Microsoft YaHei"; font-size:10pt; color:#5B4B55; }
        #root { background:#FFF8FA; }
        #header { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #FFE1EE, stop:0.5 #F3E8FF, stop:1 #E1F3FF); }
        #brand { font-size:17pt; font-weight:bold; color:#C2537B; }
        #slogan { font-size:9pt; color:#9C8590; }
        #card { background:#FFFFFF; border:1px solid #F6E1EA; border-radius:12px; }
        #cardTitle { font-size:10.5pt; font-weight:bold; color:#B45C80; }
        #stateOn { background:#DFF5EB; color:#2E8B6E; border-radius:13px; padding:5px 16px; font-weight:bold; }
        #stateOff { background:#FBE7EF; color:#C2537B; border-radius:13px; padding:5px 16px; font-weight:bold; }
        #stateWait { background:#FFF3DA; color:#A8762A; border-radius:13px; padding:5px 16px; font-weight:bold; }
        QPushButton#primary { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #F9A8C4, stop:1 #F287AE);
            color:#FFFFFF; border:none; border-radius:15px; padding:7px 24px; font-weight:bold; }
        QPushButton#primary:hover { background:#F58CB0; }
        QPushButton#mint { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #A8DCC8, stop:1 #8CCBB4);
            color:#FFFFFF; border:none; border-radius:15px; padding:7px 22px; font-weight:bold; }
        QPushButton#ghost { background:#FFF3F7; color:#B45C80; border:1px solid #F3CBDC;
            border-radius:15px; padding:6px 16px; }
        QPushButton#send { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #C6B4EC, stop:1 #AE9AE0);
            color:#FFFFFF; border:none; border-radius:15px; padding:8px 26px; font-weight:bold; }
        QPushButton:disabled { background:#F0E7EB; color:#BBA8B2; border:none; }
        QPushButton#primary:disabled { background:#F7E6EE; color:#C9AFBA; }
        QPushButton#mint:disabled { background:#E9F3EE; color:#A9C4BA; }
        QPushButton#send:disabled { background:#EDE8F6; color:#B8AED0; }
        QPushButton#ghost:disabled { background:#FBF3F6; color:#C9B6BF; border:1px solid #F3E2EA; }
        QLineEdit, QSpinBox, QComboBox { background:#FFFBFC; border:1px solid #F3D9E4; border-radius:9px;
            padding:6px 9px; selection-background-color:#F9A8C4; }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border:1px solid #F5A9C6; background:#FFFFFF; }
        QSpinBox::up-button, QSpinBox::down-button { width:0px; border:none; }
        QComboBox::drop-down { border:none; width:18px; }
        QComboBox QAbstractItemView { background:#FFFFFF; border:1px solid #F3D9E4;
            selection-background-color:#FFE3EE; selection-color:#B45C80; }
        QListWidget#members { border:none; background:transparent; }
        QListWidget#members::item { padding:6px 8px; border-radius:9px; }
        QListWidget#members::item:selected { background:#FFE3EE; color:#B45C80; }
        #scroll { background:#FFFCFD; border:none; }
        #chatHost { background:#FFFCFD; }
        #bubbleOther { background:#FFFFFF; border:1px solid #F2E2EA; border-radius:12px; }
        #bubbleMine { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #FFE1EE, stop:1 #FFD3E4); border:none; border-radius:12px; }
        #bubbleHead { color:#7C6A73; font-size:8.5pt; }
        #bubbleHeadMine { color:#B45C80; font-size:8.5pt; }
        #bubbleText { color:#4B3C44; font-size:10.5pt; }
        #sysText { color:#9B8892; font-size:9pt; }
        #hint { color:#A9959E; font-size:8.5pt; }
        #footer { color:#A9959E; font-size:9pt; }
        QScrollBar:vertical { width:9px; background:transparent; }
        QScrollBar::handle:vertical { background:#F3D3E0; border-radius:4px; min-height:26px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0px; }
    )");

    connect(m_client, &ChatClient::loginAccepted, this, &ClientWindow::onLoginAccepted);
    connect(m_client, &ChatClient::loginRejected, this, &ClientWindow::onLoginRejected);
    connect(m_client, &ChatClient::usersUpdated, this, &ClientWindow::onUsersUpdated);
    connect(m_client, &ChatClient::chatArrived, this, &ClientWindow::onChat);
    connect(m_client, &ChatClient::privateArrived, this, &ClientWindow::onPrivate);
    connect(m_client, &ChatClient::systemArrived, this, &ClientWindow::onSystem);
    connect(m_client, &ChatClient::closedByPeer, this, &ClientWindow::onClosed);
    connect(m_client, &ChatClient::failed, this, &ClientWindow::onFailed);

    setOnlineUi(false);
    m_placeholder = appendSystem("请输入昵称并连接服务器，即可加入聊天室");
}

QWidget *ClientWindow::buildHeader()
{
    QWidget *header = new QWidget(this);
    header->setObjectName("header");
    header->setFixedHeight(84);

    QHBoxLayout *layout = new QHBoxLayout(header);
    layout->setContentsMargins(24, 14, 24, 14);

    QVBoxLayout *texts = new QVBoxLayout;
    texts->setSpacing(2);
    QLabel *brand = new QLabel("陈猛亿的聊天室", header);
    brand->setObjectName("brand");
    QLabel *slogan = new QLabel("多用户群聊 · 点对点私聊 · QTcpSocket + JSON", header);
    slogan->setObjectName("slogan");
    texts->addWidget(brand);
    texts->addWidget(slogan);
    layout->addLayout(texts);
    layout->addStretch();

    m_statusLabel = new QLabel("●  未连接", header);
    m_statusLabel->setObjectName("stateOff");
    layout->addWidget(m_statusLabel);
    return header;
}

QWidget *ClientWindow::buildConnectCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(18, 12, 18, 12);
    layout->setSpacing(10);

    QLabel *nameLabel = new QLabel("昵称", card);
    nameLabel->setObjectName("hint");
    m_nameEdit = new QLineEdit(card);
    m_nameEdit->setPlaceholderText("请输入昵称");
    m_nameEdit->setMaxLength(12);
    m_nameEdit->setFixedWidth(140);

    QLabel *hostLabel = new QLabel("服务器", card);
    hostLabel->setObjectName("hint");
    m_hostEdit = new QLineEdit("127.0.0.1", card);
    m_hostEdit->setFixedWidth(130);

    QLabel *portLabel = new QLabel("端口", card);
    portLabel->setObjectName("hint");
    m_portBox = new QSpinBox(card);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    m_portBox->setFixedWidth(90);

    m_connectButton = new QPushButton("连接", card);
    m_connectButton->setObjectName("primary");
    m_connectButton->setCursor(Qt::PointingHandCursor);
    m_disconnectButton = new QPushButton("断开", card);
    m_disconnectButton->setObjectName("ghost");
    m_disconnectButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(nameLabel);
    layout->addWidget(m_nameEdit);
    layout->addSpacing(8);
    layout->addWidget(hostLabel);
    layout->addWidget(m_hostEdit);
    layout->addWidget(portLabel);
    layout->addWidget(m_portBox);
    layout->addSpacing(6);
    layout->addWidget(m_connectButton);
    layout->addWidget(m_disconnectButton);
    layout->addStretch();

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::doConnect);
    connect(m_disconnectButton, &QPushButton::clicked, this, &ClientWindow::doDisconnect);
    connect(m_nameEdit, &QLineEdit::returnPressed, this, &ClientWindow::doConnect);
    return card;
}

QWidget *ClientWindow::buildMemberCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    QHBoxLayout *head = new QHBoxLayout;
    QLabel *title = new QLabel("<span style='color:#9FD8C4;'>●</span>  在线成员", card);
    title->setObjectName("cardTitle");
    head->addWidget(title);
    head->addStretch();
    m_memberCount = new QLabel("0 人", card);
    m_memberCount->setObjectName("hint");
    head->addWidget(m_memberCount);
    layout->addLayout(head);

    m_memberList = new QListWidget(card);
    m_memberList->setObjectName("members");
    m_memberList->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_memberList, 1);

    QLabel *hint = new QLabel("单击成员即可切换私聊对象", card);
    hint->setObjectName("hint");
    layout->addWidget(hint);

    connect(m_memberList, &QListWidget::itemClicked, this, &ClientWindow::pickPrivateTarget);
    return card;
}

QWidget *ClientWindow::buildChatCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName("card");

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    QHBoxLayout *head = new QHBoxLayout;
    QLabel *title = new QLabel("<span style='color:#C6B4EC;'>●</span>  聊天大厅", card);
    title->setObjectName("cardTitle");
    head->addWidget(title);
    head->addStretch();
    m_targetHint = new QLabel("当前发送至：所有人", card);
    m_targetHint->setObjectName("hint");
    head->addWidget(m_targetHint);
    layout->addLayout(head);

    m_scroll = new QScrollArea(card);
    m_scroll->setObjectName("scroll");
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);

    m_chatHost = new QWidget;
    m_chatHost->setObjectName("chatHost");
    m_chatLayout = new QVBoxLayout(m_chatHost);
    m_chatLayout->setContentsMargins(4, 6, 4, 6);
    m_chatLayout->setSpacing(2);
    m_chatLayout->addStretch();
    m_scroll->setWidget(m_chatHost);
    layout->addWidget(m_scroll, 1);

    layout->addWidget(buildInputRow(card));
    return card;
}

QWidget *ClientWindow::buildInputRow(QWidget *parent)
{
    QWidget *row = new QWidget(parent);
    QHBoxLayout *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->setSpacing(8);

    m_targetBox = new QComboBox(row);
    m_targetBox->setFixedWidth(120);
    m_targetBox->addItem("所有人");

    m_input = new QLineEdit(row);
    m_input->setPlaceholderText("输入消息，按回车或点击发送");
    m_input->setEnabled(false);

    m_sendButton = new QPushButton("发送", row);
    m_sendButton->setObjectName("send");
    m_sendButton->setCursor(Qt::PointingHandCursor);

    layout->addWidget(m_targetBox);
    layout->addWidget(m_input, 1);
    layout->addWidget(m_sendButton);

    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::sendCurrent);
    connect(m_input, &QLineEdit::returnPressed, this, &ClientWindow::sendCurrent);
    connect(m_targetBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int index) {
        Q_UNUSED(index)
        const QString target = m_targetBox->currentText();
        m_targetHint->setText(target == "所有人" ? "当前发送至：所有人"
                                                 : QString("当前发送至：%1（私聊）").arg(target));
    });
    return row;
}

void ClientWindow::doConnect()
{
    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        showTip("昵称不能为空", "请先输入昵称再连接服务器。");
        m_nameEdit->setFocus();
        return;
    }

    m_me = name;
    m_connectButton->setEnabled(false);
    m_disconnectButton->setEnabled(true);
    m_nameEdit->setEnabled(false);
    m_hostEdit->setEnabled(false);
    m_portBox->setEnabled(false);
    m_statusLabel->setText("●  连接中");
    m_statusLabel->setObjectName("stateWait");
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);

    m_client->connectToServer(m_hostEdit->text().trimmed(),
                              static_cast<quint16>(m_portBox->value()), name);
}

void ClientWindow::doDisconnect()
{
    if (m_client->isOnline())
        m_client->disconnectFromServer();
    resetUi();
    appendSystem("已主动退出聊天室");
}

void ClientWindow::sendCurrent()
{
    if (!m_client->isOnline())
        return;

    const QString text = m_input->text().trimmed();
    if (text.isEmpty())
        return;

    const QString target = m_targetBox->currentText();
    if (target == "所有人")
        m_client->sendChat(text);
    else
        m_client->sendPrivate(target, text);

    m_input->clear();
    m_input->setFocus();
}

void ClientWindow::onLoginAccepted(const QStringList &users)
{
    m_me = m_client->name();
    setWindowTitle(QString("陈猛亿的聊天室 - %1").arg(m_me));
    if (m_placeholder) {
        m_placeholder->deleteLater();
        m_placeholder = nullptr;
    }
    setOnlineUi(true);
    refreshMembers(users);
    appendSystem(QString("已连接服务器，昵称：%1，当前在线 %2 人").arg(m_me).arg(users.size()));
    m_input->setFocus();
    m_footerLabel->setText(QString("已连接 %1:%2    身份 %3")
                               .arg(m_hostEdit->text()).arg(m_portBox->value()).arg(m_me));
}

void ClientWindow::onLoginRejected(const QString &reason)
{
    showTip("登录被拒绝", reason);
    resetUi();
}

void ClientWindow::onUsersUpdated(const QStringList &users)
{
    refreshMembers(users);
}

void ClientWindow::onChat(const QString &from, const QString &text, const QString &time)
{
    appendBubble(from, text, time, from == m_me, false);
}

void ClientWindow::onPrivate(const QString &from, const QString &to, const QString &text, const QString &time)
{
    if (from == m_me)
        appendBubble(QString("%1 → %2").arg(from, to), text, time, true, true);
    else
        appendBubble(QString("%1 → 我").arg(from), text, time, false, true);
}

void ClientWindow::onSystem(const QString &text)
{
    appendSystem(text);
}

void ClientWindow::onClosed(const QString &reason)
{
    resetUi();
    if (!reason.isEmpty()) {
        appendSystem(reason);
        showTip("连接已断开", reason);
    } else {
        appendSystem("已断开与服务器的连接");
    }
}

void ClientWindow::onFailed(const QString &reason)
{
    resetUi();
    showTip("连接失败", reason);
}

void ClientWindow::pickPrivateTarget()
{
    QListWidgetItem *item = m_memberList->currentItem();
    if (!item || item->text() == m_me)
        return;
    const int index = m_targetBox->findText(item->text());
    if (index >= 0)
        m_targetBox->setCurrentIndex(index);
}

void ClientWindow::appendBubble(const QString &name, const QString &text, const QString &time,
                                bool mine, bool isPrivate)
{
    QWidget *row = new QWidget(m_chatHost);
    QHBoxLayout *layout = new QHBoxLayout(row);
    layout->setContentsMargins(8, 3, 8, 3);
    layout->setSpacing(8);

    QFrame *bubble = new QFrame(row);
    bubble->setObjectName(mine ? "bubbleMine" : "bubbleOther");
    bubble->setMaximumWidth(520);

    QVBoxLayout *inner = new QVBoxLayout(bubble);
    inner->setContentsMargins(12, 7, 12, 9);
    inner->setSpacing(3);

    QString head = name;
    if (isPrivate)
        head += "  ·  私聊";
    QLabel *headLabel = new QLabel(QString("%1   <span style='color:#B7A6AF;'>%2</span>")
                                       .arg(head.toHtmlEscaped(), time.toHtmlEscaped()), bubble);
    headLabel->setObjectName(mine ? "bubbleHeadMine" : "bubbleHead");

    QLabel *body = new QLabel(text, bubble);
    body->setObjectName("bubbleText");
    body->setWordWrap(true);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);

    const QFontMetrics metrics(body->font());
    const int widest = metrics.horizontalAdvance(text);
    bubble->setMinimumWidth(qBound(150, widest + 34, 520));

    inner->addWidget(headLabel);
    inner->addWidget(body);

    if (mine) {
        layout->addStretch();
        layout->addWidget(bubble);
    } else {
        QLabel *avatar = new QLabel(row);
        avatar->setPixmap(makeAvatar(name, 30));
        avatar->setFixedSize(30, 30);
        avatar->setScaledContents(true);
        layout->addWidget(avatar, 0, Qt::AlignTop);
        layout->addWidget(bubble);
        layout->addStretch();
    }

    m_chatLayout->insertWidget(m_chatLayout->count() - 1, row);
    scrollToBottom();
}

QLabel *ClientWindow::appendSystem(const QString &text)
{
    QLabel *label = new QLabel(text, m_chatHost);
    label->setObjectName("sysText");
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    label->setContentsMargins(0, 4, 0, 4);
    m_chatLayout->insertWidget(m_chatLayout->count() - 1, label);
    scrollToBottom();
    return label;
}

void ClientWindow::refreshMembers(const QStringList &users)
{
    m_memberList->clear();
    for (const QString &name : users) {
        QString label = name;
        if (name == m_me)
            label += "（我）";
        QListWidgetItem *item = new QListWidgetItem(makeAvatar(name), label, m_memberList);
        item->setData(Qt::UserRole, name);
        item->setSizeHint(QSize(0, 36));
    }
    m_memberCount->setText(QString("%1 人").arg(users.size()));

    const QString current = m_targetBox->currentText();
    m_targetBox->blockSignals(true);
    m_targetBox->clear();
    m_targetBox->addItem("所有人");
    for (const QString &name : users) {
        if (name != m_me)
            m_targetBox->addItem(name);
    }
    int index = m_targetBox->findText(current);
    m_targetBox->setCurrentIndex(index > 0 ? index : 0);
    m_targetBox->blockSignals(false);

    const QString target = m_targetBox->currentText();
    m_targetHint->setText(target == "所有人" ? "当前发送至：所有人"
                                             : QString("当前发送至：%1（私聊）").arg(target));

    setOnlineUi(m_client->isOnline());
}

void ClientWindow::setOnlineUi(bool online)
{
    m_input->setEnabled(online);
    m_sendButton->setEnabled(online);
    m_targetBox->setEnabled(online);
    m_disconnectButton->setEnabled(online || !m_connectButton->isEnabled());
    m_connectButton->setEnabled(!online);
    m_nameEdit->setEnabled(!online);
    m_hostEdit->setEnabled(!online);
    m_portBox->setEnabled(!online);

    m_statusLabel->setText(online ? "●  在线" : "●  未连接");
    m_statusLabel->setObjectName(online ? "stateOn" : "stateOff");
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void ClientWindow::resetUi()
{
    setWindowTitle("陈猛亿的聊天室 - 客户端");
    setOnlineUi(false);
    m_memberList->clear();
    m_memberCount->setText("0 人");
    m_targetBox->clear();
    m_targetBox->addItem("所有人");
    m_disconnectButton->setEnabled(false);
    m_footerLabel->setText("未连接服务器");
}

void ClientWindow::scrollToBottom()
{
    QTimer::singleShot(0, this, [this]() {
        m_scroll->verticalScrollBar()->setValue(m_scroll->verticalScrollBar()->maximum());
    });
    QTimer::singleShot(120, this, [this]() {
        m_scroll->verticalScrollBar()->setValue(m_scroll->verticalScrollBar()->maximum());
    });
}

void ClientWindow::showTip(const QString &title, const QString &text)
{
    if (m_tip) {
        m_tip->close();
        m_tip = nullptr;
    }
    m_tip = new QMessageBox(QMessageBox::Warning, title, text, QMessageBox::NoButton, this);
    m_tip->addButton("确定", QMessageBox::AcceptRole);
    m_tip->setAttribute(Qt::WA_DeleteOnClose);
    m_tip->setWindowModality(Qt::WindowModal);
    m_tip->open();
}

void ClientWindow::closeEvent(QCloseEvent *event)
{
    if (m_client->isOnline())
        m_client->disconnectFromServer();
    QWidget::closeEvent(event);
}
