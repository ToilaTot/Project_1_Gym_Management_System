#include "add_staff_page.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "customers.h"
#include "globals.h"

AddStaffPage::AddStaffPage(QWidget* parent) : PageBase(parent) {
    setObjectName("addStaffPage");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(12);

    auto* title = new QLabel("Thêm nhân viên", this);
    title->setObjectName("pageTitle");
    layout->addWidget(title);
    auto* intro = new QLabel("Mã nhân viên tự sinh, mật khẩu mặc định bằng mã nhân viên.", this);
    intro->setObjectName("hintLabel");
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    nameEdit = new QLineEdit(this);
    nameEdit->setObjectName("staffNameEdit");
    nameEdit->setPlaceholderText("Họ tên nhân viên");
    nameEdit->setFixedWidth(360);
    form->addRow("Họ tên", nameEdit);
    layout->addLayout(form);

    auto* buttonRow = new QHBoxLayout();
    auto* create = new QPushButton("Tạo nhân viên", this);
    create->setObjectName("createStaffButton");
    create->setProperty("variant", "primary");
    create->setCursor(Qt::PointingHandCursor);
    connect(create, &QPushButton::clicked, this, &AddStaffPage::CreateClicked);
    connect(nameEdit, &QLineEdit::returnPressed, create, &QPushButton::click);
    buttonRow->addWidget(create);
    buttonRow->addStretch();
    layout->addLayout(buttonRow);

    resultLabel = new QLabel(this);
    resultLabel->setObjectName("staffResultLabel");
    resultLabel->setTextFormat(Qt::PlainText);
    resultLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);   // chép được mã
    resultLabel->setWordWrap(true);
    resultLabel->setVisible(false);
    layout->addWidget(resultLabel);
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("statusLabel");
    statusLabel->setWordWrap(true);
    statusLabel->setVisible(false);
    layout->addWidget(statusLabel);
    layout->addStretch();
}

void AddStaffPage::Refresh() {
    nameEdit->clear();
    resultLabel->clear();
    resultLabel->setVisible(false);
    ShowStatus(statusLabel, "", false);
}

void AddStaffPage::CreateClicked() {
    resultLabel->setVisible(false);
    std::string name = nameEdit->text().trimmed().toStdString();
    if (name.empty()) {
        ShowStatus(statusLabel, "Nhập họ tên nhân viên.", true);
        return;
    }
    std::string id = AddStaff(name);
    if (id.empty()) {
        ShowStatus(statusLabel, "Họ tên không được chứa dấu | hoặc xuống dòng, và không được đúng bằng 0.", true);
        return;
    }
    ShowStatus(statusLabel, "", false);
    nameEdit->clear();   // bấm lần nữa không tạo trùng
    resultLabel->setText(QString("Đã tạo nhân viên %1\nMã nhân viên: %2\nMật khẩu mặc định: %3")
                             .arg(QString::fromStdString(staffs.at(id).name), QString::fromStdString(id),
                                  QString::fromStdString(accounts.at(id).password)));
    resultLabel->setVisible(true);
}
