#include "dialogs.h"

#include <QMessageBox>
#include <QPushButton>
#include <QStyle>

bool AskConfirm(QWidget* parent, const QString& title, const QString& text,
                const QString& confirmText, bool danger) {
    QMessageBox box(parent);
    box.setObjectName("confirmBox");
    box.setWindowTitle(title);
    box.setText(text);
    box.setIcon(QMessageBox::NoIcon);
    QPushButton* confirm = box.addButton(confirmText, QMessageBox::AcceptRole);
    confirm->setObjectName(danger ? "dangerButton" : "okButton");
    confirm->setProperty("variant", danger ? "danger" : "primary");
    QPushButton* cancel = box.addButton("Hủy", QMessageBox::RejectRole);
    cancel->setObjectName("secondaryButton");
    // objectName và property đặt sau khi nút đã được tạo: cho style áp lại luật theo selector.
    for (QPushButton* b : {confirm, cancel}) {
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
    box.setDefaultButton(cancel);
    box.setEscapeButton(cancel);
    box.exec();
    return box.clickedButton() == confirm;
}

void ShowNotice(QWidget* parent, const QString& title, const QString& text) {
    auto* box = new QMessageBox(parent);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setObjectName("noticeBox");
    box->setWindowTitle(title);
    box->setText(text);
    box->setIcon(QMessageBox::Warning);
    QPushButton* ok = box->addButton("Đã hiểu", QMessageBox::AcceptRole);
    ok->setObjectName("okButton");
    ok->setProperty("variant", "primary");
    ok->style()->unpolish(ok);
    ok->style()->polish(ok);
    box->setDefaultButton(ok);
    box->open();
}
