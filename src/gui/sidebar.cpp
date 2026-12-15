#include "sidebar.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

Sidebar::Sidebar(QWidget* parent) : QFrame(parent) {
    setObjectName("sidebar");
    setFixedWidth(240);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 20, 14, 16);
    layout->setSpacing(4);

    auto* title = new QLabel("GYM MANAGER", this);
    title->setObjectName("appTitle");
    auto* subtitle = new QLabel("Quản lý phòng gym", this);
    subtitle->setObjectName("appSubtitle");
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(14);

    itemLayout = new QVBoxLayout();
    itemLayout->setSpacing(4);
    layout->addLayout(itemLayout);
    layout->addStretch();

    footer = new QLabel(this);
    footer->setObjectName("sidebarFooter");
    footer->setWordWrap(true);
    layout->addWidget(footer);

    buttonGroup = new QButtonGroup(this);
    buttonGroup->setExclusive(true);
    connect(buttonGroup, &QButtonGroup::idClicked, this, &Sidebar::PageSelected);
}

void Sidebar::AddSection(const QString& title) {
    auto* label = new QLabel(title, this);
    label->setObjectName("sectionTitle");
    if (itemLayout->count() > 0) itemLayout->addSpacing(10);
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
