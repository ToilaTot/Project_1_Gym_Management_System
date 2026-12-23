// Test các trang B5: Duyệt yêu cầu, Gửi yêu cầu, Thông tin của tôi, Thẻ sắp hết hạn.
// Chạy với platform "offscreen"; hộp thoại modal được điều khiển trong cùng tiến trình bằng QTimer.
#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

#include <QApplication>
#include <QComboBox>
#include <QDeadlineTimer>
#include <QDir>
#include <QFrame>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QThread>
#include <QTimer>

#include "test_helpers.h"
#include "customers.h"
#include "date_format.h"
#include "date_utils.h"
#include "expiring_page.h"
#include "globals.h"
#include "gui_app.h"
#include "main_window.h"
#include "my_info_page.h"
#include "renewal.h"
#include "review_page.h"
#include "send_request_page.h"
#include "storage.h"

using namespace std;
namespace fs = std::filesystem;

static int T;   // hôm nay, số ngày kể từ 1_1_2000

static void ResetData() {
    customers.clear(); accounts.clear(); staffs.clear(); gymPackages.clear();
    transactions.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    renewQueueOpen = true;
    today = GetToday();
    T = ConvertToDays(today);
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
    struct Row { const char* id; const char* name; const char* phone; int offset; };
    const Row rows[] = {
        {"KH000001", "Nguyễn Văn An", "0901", 3},       // sắp hết hạn
        {"KH000002", "Trần Thị Bình", "", 90},          // còn lâu, không có SĐT
        {"KH000003", "Lê Đức Cường", "0903", -4},       // đã hết hạn
        {"KH000004", "Phạm Đình Dũng", "0904", 0},      // hết hạn hôm nay
        {"KH000005", "Hoàng Văn Em", "0905", 8},        // còn 8 ngày: ngoài ngưỡng
    };
    for (const Row& r : rows) {
        string expiry = ToDateString(T + r.offset);
        customers[r.id] = {r.id, r.name, r.phone, ToDateString(T - 100), expiry};
        accounts[r.id] = {r.id, r.id, Role::MEMBER};
        expiryHeap.push({T + r.offset, r.id});
    }
    customerCounter = 5;
}

template <class W>
static W* Find(QWidget& parent, const char* objectName) {
    auto* w = parent.findChild<W*>(objectName);
    assert(w);
    return w;
}

static QString Text(QWidget& parent, const char* objectName) {
    return Find<QLabel>(parent, objectName)->text();
}

// Chạy trigger() (mở hộp thoại modal) và bấm nút buttonName trong hộp thoại đó.
static void AnswerModal(const char* buttonName, const function<void()>& trigger) {
    bool ran = false;
    QTimer::singleShot(0, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        assert(box && "không có hộp thoại xác nhận nào mở");
        Find<QPushButton>(*box, buttonName)->click();
        ran = true;
    });
    trigger();
    assert(ran);
}

// Chờ hết thời gian khóa nút sau một lần xử lý.
static void WaitUntilEnabled(QPushButton* button) {
    QDeadlineTimer deadline(5000);
    while (!button->isEnabled() && !deadline.hasExpired()) {
        QCoreApplication::processEvents();
        QThread::msleep(20);
    }
    assert(button->isEnabled());
}

static void SaveShot(QWidget& w, const QString& name) {
    QString dir = qEnvironmentVariable("GYM_SHOT_DIR");
    if (dir.isEmpty()) return;
    QCoreApplication::processEvents();
    w.grab().save(QDir(dir).filePath(name + ".png"));
}

static void TestReviewPage() {
    ResetData();
    ReviewPage page;
    page.resize(900, 600);
    page.show();
    auto* approve = Find<QPushButton>(page, "approveButton");
    auto* reject = Find<QPushButton>(page, "rejectButton");
    auto* back = Find<QPushButton>(page, "backButton");

    // ---- Hàng đợi rỗng ----
    assert(Text(page, "requestCountLabel").contains("Không có yêu cầu nào"));
    assert(!approve->isEnabled() && !reject->isEnabled() && back->isEnabled());

    // ---- Hiện yêu cầu đầu hàng đợi kèm hạn mới dự kiến, chưa đổi dữ liệu ----
    assert(SendRenewRequest("KH000001", "3M"));
    assert(SendRenewRequest("KH000003", "1M"));
    assert(SendRenewRequest("KH000002", "1M"));
    page.Refresh();
    assert(Text(page, "requestCountLabel").contains("3 yêu cầu"));
    assert(Text(page, "requestCustomerLabel") == "Khách: KH000001 - Nguyễn Văn An - 0901");
    assert(Text(page, "currentExpiryLabel").contains("Còn 3 ngày"));
    assert(Text(page, "newExpiryLabel") == "Hạn mới dự kiến: " + ToDisplayDate(ToDateString(T + 93)));
    assert(Text(page, "hintLabel").contains("nối tiếp"));
    assert(customers.at("KH000001").expiryDate == ToDateString(T + 3));
    SaveShot(page, "b5_review");

    // ---- Quay lại: phát tín hiệu, không xử lý gì ----
    int backs = 0;
    QObject::connect(&page, &ReviewPage::BackRequested, [&] { backs++; });
    back->click();
    assert(backs == 1 && renewQueue.size() == 3 && renewQueue.front() == "KH000001");
    assert(customers.at("KH000001").expiryDate == ToDateString(T + 3));

    // ---- Đồng ý: hạn thật bằng hạn đã xem trước ----
    approve->click();
    assert(customers.at("KH000001").expiryDate == ToDateString(T + 93));
    assert(!renewRequests.count("KH000001") && renewQueue.size() == 2);
    assert(Text(page, "statusLabel").contains("Đã duyệt yêu cầu của KH000001"));

    // Bấm tiếp ngay (bấm đúp): nút đang khóa, yêu cầu kế tiếp không bị xử lý
    assert(!approve->isEnabled() && !reject->isEnabled());
    approve->click();
    assert(renewQueue.size() == 2 && renewQueue.front() == "KH000003");
    assert(customers.at("KH000003").expiryDate == ToDateString(T - 4));

    // ---- Yêu cầu kế tiếp: thẻ đã hết hạn, tính từ hôm nay ----
    assert(Text(page, "requestCustomerLabel").contains("KH000003"));
    assert(Text(page, "newExpiryLabel") == "Hạn mới dự kiến: " + ToDisplayDate(ToDateString(T + 30)));
    assert(Text(page, "hintLabel").contains("từ hôm nay"));
    WaitUntilEnabled(approve);

    // ---- Từ chối rồi Hủy ở hộp thoại: không xử lý ----
    AnswerModal("secondaryButton", [&] { reject->click(); });
    assert(renewQueue.size() == 2 && renewRequests.count("KH000003"));

    // ---- Từ chối, xác nhận: bỏ yêu cầu, hạn không đổi ----
    AnswerModal("dangerButton", [&] { reject->click(); });
    assert(renewQueue.size() == 1 && !renewRequests.count("KH000003"));
    assert(customers.at("KH000003").expiryDate == ToDateString(T - 4));
    assert(Text(page, "statusLabel").contains("Đã từ chối yêu cầu của KH000003"));

    // ---- Đầu hàng đợi đổi sau khi trang đã vẽ: không xử lý nhầm yêu cầu khác ----
    WaitUntilEnabled(approve);
    ProcessNextRequest(false);
    assert(SendRenewRequest("KH000005", "1M"));
    approve->click();
    assert(renewQueue.size() == 1 && renewQueue.front() == "KH000005");
    assert(customers.at("KH000005").expiryDate == ToDateString(T + 8));
    assert(Text(page, "statusLabel").contains("Hàng đợi vừa thay đổi"));

    // ---- Khách đã bị xóa: chỉ bỏ được yêu cầu, không hỏi xác nhận ----
    assert(RemoveCustomer("KH000005"));
    page.Refresh();
    assert(Text(page, "requestCustomerLabel").contains("đã bị xóa"));
    assert(!approve->isEnabled() && reject->isEnabled() && reject->text() == "Bỏ yêu cầu");
    reject->click();
    assert(renewQueue.empty() && renewRequests.empty());
    assert(Text(page, "requestCountLabel").contains("Không có yêu cầu nào"));

    // ---- Gói không còn tồn tại: không đồng ý được, vẫn từ chối được ----
    assert(SendRenewRequest("KH000002", "3M"));
    gymPackages.erase("3M");
    ReviewPage orphan;
    assert(!Find<QPushButton>(orphan, "approveButton")->isEnabled());
    assert(Find<QPushButton>(orphan, "rejectButton")->isEnabled());
    assert(Text(orphan, "packageInfoLabel").contains("không còn tồn tại"));
}

static void TestSendRequestPage() {
    ResetData();
    SendRequestPage page("KH000002");
    page.resize(900, 600);
    page.show();
    auto* combo = Find<QComboBox>(page, "requestPackageCombo");
    auto* send = Find<QPushButton>(page, "sendRequestButton");

    assert(combo->count() == 2 && combo->currentIndex() == -1 && !send->isEnabled());
    combo->setCurrentIndex(combo->findData("3M"));
    assert(send->isEnabled());
    assert(Text(page, "newExpiryLabel") == "Hạn mới dự kiến: " + ToDisplayDate(ToDateString(T + 180)));
    assert(renewRequests.empty());                        // xem trước không gửi gì

    send->click();
    assert(renewRequests.at("KH000002") == "3M" && renewQueue.size() == 1);
    assert(customers.at("KH000002").expiryDate == ToDateString(T + 90));   // chưa duyệt: hạn không đổi
    assert(Text(page, "statusLabel").contains("Đã gửi yêu cầu gia hạn gói 3M"));
    assert(!send->isEnabled() && !combo->isEnabled());
    assert(Find<QFrame>(page, "infoCard")->findChild<QLabel*>("hintLabel")->text().contains("chờ nhân viên duyệt"));

    // Mở lại trang khi còn yêu cầu chờ: hiện đúng gói đã xin, vẫn khóa
    SendRequestPage again("KH000002");
    assert(Find<QComboBox>(again, "requestPackageCombo")->currentData().toString() == "3M");
    assert(!Find<QPushButton>(again, "sendRequestButton")->isEnabled());

    // Nhân viên xử lý xong: gửi được yêu cầu mới
    ProcessNextRequest(false);
    page.Refresh();
    assert(combo->isEnabled() && send->isEnabled());

    // Yêu cầu của hội viên khác không ảnh hưởng
    assert(SendRenewRequest("KH000001", "1M"));
    page.Refresh();
    assert(send->isEnabled());
    SaveShot(page, "b5_send_request");
}

// Hàng đợi đóng: hội viên thấy thông báo, không gửi được; mở lại thì gửi được.
static void TestSendRequestClosed() {
    ResetData();
    renewQueueOpen = false;
    SendRequestPage page("KH000002");
    page.show();
    auto* combo = Find<QComboBox>(page, "requestPackageCombo");
    auto* send = Find<QPushButton>(page, "sendRequestButton");
    auto* closed = Find<QLabel>(page, "queueClosedLabel");
    combo->setCurrentIndex(combo->findData("3M"));
    assert(!closed->isHidden() && !send->isEnabled());
    assert(closed->text() == "Phòng gym tạm ngừng nhận yêu cầu gia hạn, vui lòng thử lại sau");
    send->click();
    assert(renewRequests.empty() && renewQueue.empty());

    renewQueueOpen = true;
    page.Refresh();
    assert(closed->isHidden() && send->isEnabled());
    send->click();
    assert(renewRequests.at("KH000002") == "3M");

    MainWindow member("KH000001");                        // hội viên không thấy dải nhắc của nhân viên
    assert(Find<QLabel>(member, "queueNotice")->isHidden());
}

// Hai khung của trang Thông tin của tôi: cạnh nhau, rộng bằng nhau, căn đầu trên, không cắt chữ.
static void CheckMyInfoCards(MyInfoPage& page) {
    QCoreApplication::processEvents();
    auto cards = page.findChildren<QFrame*>("infoCard");
    assert(cards.size() == 2);
    assert(cards[0]->y() == cards[1]->y() && cards[0]->geometry().right() < cards[1]->x());
    assert(qAbs(cards[0]->width() - cards[1]->width()) <= 1);
    assert(cards[1]->geometry().right() < page.width());
    const QStringList expected[] = {
        {"Thông tin hội viên", "Mã hội viên", "Họ tên", "SĐT", "Ngày đăng ký"},
        {"Thẻ tập của tôi", "Ngày hết hạn thẻ", "Số ngày còn lại"}};
    for (int i = 0; i < 2; i++) {
        QStringList captions;
        int lastY = -1;
        for (QLabel* label : cards[i]->findChildren<QLabel*>()) {
            assert(cards[i]->rect().contains(label->geometry()));
            assert(label->width() >= label->minimumSizeHint().width());
            assert(label->height() >= (label->wordWrap() ? label->heightForWidth(label->width())
                                                         : label->sizeHint().height()));
            if (label->objectName() != "dialogTitle" && label->objectName() != "fieldLabel") continue;
            assert(label->y() > lastY);
            lastY = label->y();
            captions << label->text();
        }
        assert(captions == expected[i]);
    }
}

static void TestMyInfoPage() {
    ResetData();
    MyInfoPage page("KH000001");
    page.resize(900, 600);
    page.show();
    assert(Text(page, "myIdLabel") == "KH000001");
    assert(Text(page, "myNameLabel") == "Nguyễn Văn An");
    assert(Text(page, "myPhoneLabel") == "0901");
    assert(Text(page, "myRegisterLabel") == ToDisplayDate(ToDateString(T - 100)));
    assert(Text(page, "myExpiryLabel") == ToDisplayDate(ToDateString(T + 3)));
    assert(Text(page, "myExpiryStatusLabel") == "Còn 3 ngày");
    assert(Find<QLabel>(page, "myExpiryStatusLabel")->property("warn").toBool());
    CheckMyInfoCards(page);
    SaveShot(page, "b5_my_info");

    assert(RenewPackage("KH000001", "3M"));               // gia hạn ở nơi khác
    page.Refresh();
    assert(Text(page, "myExpiryLabel") == ToDisplayDate(ToDateString(T + 93)));
    assert(Text(page, "myExpiryStatusLabel") == "Còn 93 ngày");
    assert(!Find<QLabel>(page, "myExpiryStatusLabel")->property("warn").toBool());

    MyInfoPage noPhone("KH000002");
    assert(Text(noPhone, "myPhoneLabel") == "(không có)");
    // Cửa sổ nhỏ nhất (900 trừ thanh bên 240), tên dài, thẻ đã hết hạn lâu: chữ xuống dòng, không bị cắt
    customers["KH000003"].name = "Nguyễn Hoàng Phương Thảo Nguyên Anh";
    customers["KH000003"].expiryDate = ToDateString(T - 400);
    MyInfoPage expired("KH000003");
    expired.resize(660, 600);
    expired.show();
    assert(Text(expired, "myExpiryStatusLabel") == "Đã hết hạn 400 ngày");
    assert(Find<QLabel>(expired, "myExpiryStatusLabel")->property("warn").toBool());
    CheckMyInfoCards(expired);
    SaveShot(expired, "b5_my_info_narrow");
}

static void TestExpiringPage() {
    ResetData();
    ExpiringPage page;
    page.resize(900, 600);
    page.show();
    auto* table = Find<QTableWidget>(page, "expiringTable");

    // Chỉ thẻ còn 0..7 ngày, sớm hết hạn nhất ở trên
    assert(table->rowCount() == 2);
    assert(table->item(0, 0)->text() == "KH000004" && table->item(0, 4)->text() == "Hết hạn hôm nay");
    assert(table->item(1, 0)->text() == "KH000001" && table->item(1, 4)->text() == "Còn 3 ngày");
    assert(table->item(1, 3)->text() == ToDisplayDate(ToDateString(T + 3)));
    assert(Text(page, "expiringCountLabel") == "Tổng: 2 khách");
    SaveShot(page, "b5_expiring");

    // Đọc lại nhiều lần không mất dòng (CollectExpiringSoon đẩy lại phần tử hợp lệ)
    page.Refresh();
    page.Refresh();
    assert(table->rowCount() == 2);

    // Gia hạn và xóa ở nơi khác: biến mất khỏi bảng
    assert(RenewPackage("KH000001", "1M"));
    page.Refresh();
    assert(table->rowCount() == 1 && table->item(0, 0)->text() == "KH000004");
    assert(RemoveCustomer("KH000004"));
    page.Refresh();
    assert(table->rowCount() == 0);
    assert(Text(page, "expiringCountLabel") == "Không có thẻ nào sắp hết hạn.");
}

static void TestMainWindowIntegration() {
    ResetData();
    string staffID = AddTestStaff("Tran Quan Ly");

    // Hội viên gửi yêu cầu từ cửa sổ của mình
    {
        MainWindow member("KH000002");
        auto* stack = Find<QStackedWidget>(member, "pageStack");
        assert(qobject_cast<MyInfoPage*>(stack->widget(0)));
        auto* send = qobject_cast<SendRequestPage*>(stack->widget(1));
        assert(send);
        assert(member.findChild<ReviewPage*>() == nullptr && member.findChild<ExpiringPage*>() == nullptr);
        auto* combo = Find<QComboBox>(*send, "requestPackageCombo");
        combo->setCurrentIndex(combo->findData("1M"));
        Find<QPushButton>(*send, "sendRequestButton")->click();
    }

    // Nhân viên thấy yêu cầu đó khi mở trang Duyệt
    MainWindow staff(staffID);
    staff.show();
    auto* stack = Find<QStackedWidget>(staff, "pageStack");
    auto* review = qobject_cast<ReviewPage*>(stack->widget(2));
    assert(review && qobject_cast<ExpiringPage*>(stack->widget(3)));
    assert(staff.findChild<MyInfoPage*>() == nullptr && staff.findChild<SendRequestPage*>() == nullptr);
    auto nav = staff.findChildren<QPushButton*>("navButton");

    // Quay lại đưa về trang vừa rời (ở đây là Gia hạn trực tiếp), yêu cầu còn nguyên
    nav[1]->click();
    nav[2]->click();
    assert(stack->currentIndex() == 2);
    assert(Text(*review, "requestCustomerLabel").contains("KH000002"));
    SaveShot(staff, "b5_main_review");
    Find<QPushButton>(*review, "backButton")->click();
    assert(stack->currentIndex() == 1 && nav[1]->isChecked() && !nav[2]->isChecked());
    assert(renewRequests.count("KH000002") == 1);

    nav[2]->click();
    Find<QPushButton>(*review, "approveButton")->click();
    assert(customers.at("KH000002").expiryDate == ToDateString(T + 120));
    assert(renewQueue.empty());
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);

    // Các cửa sổ gọi SaveAll khi đóng: ghi vào thư mục tạm, không đụng data/ thật.
    dataDir = (fs::temp_directory_path() / "gym_test_gui_requests").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    TestReviewPage();
    TestSendRequestPage();
    TestSendRequestClosed();
    TestMyInfoPage();
    TestExpiringPage();
    TestMainWindowIntegration();

    fs::remove_all(dataDir);
    cout << "test_gui_requests: OK\n";
    return 0;
}
