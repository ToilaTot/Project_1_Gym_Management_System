#include "sidebar.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

Sidebar::Sidebar(QWidget* parent) : QFrame(parent) {
    setObjectName("sidebar");
    setFixedWidth(240);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    // Dải tiêu đề app, rộng hết thanh bên
    auto* header = new QFrame(this);
    header->setObjectName("appHeader");
    auto* headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(14, 20, 14, 12);
    headerLayout->setSpacing(4);
    auto* title = new QLabel("GYM MANAGER", header);
    title->setObjectName("appTitle");
    auto* subtitle = new QLabel("Quản lý phòng gym", header);
    subtitle->setObjectName("appSubtitle");
    headerLayout->addWidget(title);
    headerLayout->addWidget(subtitle);
    outer->addWidget(header);

    auto* layout = new QVBoxLayout();
    layout->setContentsMargins(14, 12, 14, 16);
    layout->setSpacing(4);
    outer->addLayout(layout, 1);

    // Người đang đăng nhập
    auto* userCard = new QFrame(this);
    userCard->setObjectName("userCard");
    auto* userLayout = new QVBoxLayout(userCard);
    userLayout->setContentsMargins(12, 10, 12, 10);
    userLayout->setSpacing(2);
    userNameLabel = new QLabel(userCard);
    userNameLabel->setObjectName("userName");
    userNameLabel->setWordWrap(true);
    userInfoLabel = new QLabel(userCard);
    userInfoLabel->setObjectName("userInfo");
    userLayout->addWidget(userNameLabel);
    userLayout->addWidget(userInfoLabel);
    layout->addWidget(userCard);
    layout->addSpacing(10);

    // Các mục menu nằm trong vùng cuộn: menu admin dài, cửa sổ thấp vẫn bấm được mọi mục.
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("navScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->verticalScrollBar()->setObjectName("navScrollBar");
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QFrame(scroll);
    content->setObjectName("navContent");
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    itemLayout = new QVBoxLayout();
    itemLayout->setSpacing(4);
    contentLayout->addLayout(itemLayout);
    contentLayout->addStretch();
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);

    footer = new QLabel(this);
    footer->setObjectName("sidebarFooter");
    footer->setWordWrap(true);
    layout->addWidget(footer);
    layout->addSpacing(6);

    auto* logoutButton = new QPushButton("Đăng xuất", this);
    logoutButton->setObjectName("logoutButton");
    logoutButton->setCursor(Qt::PointingHandCursor);
    layout->addWidget(logoutButton);
    connect(logoutButton, &QPushButton::clicked, this, &Sidebar::LogoutClicked);

    buttonGroup = new QButtonGroup(this);
    buttonGroup->setExclusive(true);
    connect(buttonGroup, &QButtonGroup::idClicked, this, &Sidebar::PageSelected);
}

void Sidebar::SetUser(const QString& name, const QString& ID, const QString& roleText) {
    userNameLabel->setText(name.isEmpty() ? ID : name);
    userInfoLabel->setText(ID + "  ·  " + roleText);
}

void Sidebar::SetCompact() {
    setProperty("compact", true);
    itemLayout->setSpacing(2);
}

void Sidebar::AddSection(const QString& title) {
    auto* label = new QLabel(title, this);
    label->setObjectName("sectionTitle");
    if (itemLayout->count() > 0) itemLayout->addSpacing(property("compact").toBool() ? 6 : 10);
    itemLayout->addWidget(label);
}

void Sidebar::AddButton(const QString& text, int id) {
    auto* button = new QPushButton(text, this);
    button->setObjectName("navButton");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    buttonGroup->addButton(button, id);
    itemLayout->addWidget(button);
}

void Sidebar::SelectButton(int id) {
    if (QAbstractButton* button = buttonGroup->button(id)) button->setChecked(true);
}

void Sidebar::SetFooter(const QString& text) { footer->setText(text); }
