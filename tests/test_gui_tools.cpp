// Test các trang B6: Thống kê, Quản lý bài tập, Gợi ý bài tập, Đổi mật khẩu, Thêm nhân viên.
// Chạy với platform "offscreen"; hộp thoại modal được điều khiển trong cùng tiến trình bằng QTimer.
#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

#include <QApplication>
#include <QCalendarWidget>
#include <QDateEdit>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>

#include "test_helpers.h"
#include "auth.h"
#include "change_password_page.h"
#include "customers.h"
#include "date_format.h"
#include "date_utils.h"
#include "exercise_dialog.h"
#include "exercises.h"
#include "exercises_page.h"
#include "globals.h"
#include "gui_app.h"
#include "main_window.h"
#include "registrations.h"
#include "stats_page.h"
#include "storage.h"
#include "suggest_page.h"
#include "text_utils.h"

using namespace std;
namespace fs = std::filesystem;

static void ResetData() {
    customers.clear(); accounts.clear(); staffs.clear(); gymPackages.clear();
    exercises.clear(); renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    today = "16_12_2026";
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    ExtendPrefixSum(ConvertToDays(today));
}

template <class W>
static W* Find(QWidget& parent, const char* objectName) {
    auto* w = parent.findChild<W*>(objectName);
    assert(w);
    return w;
}

static QLabel* Label(QWidget& parent, const char* objectName) { return Find<QLabel>(parent, objectName); }
static void Click(QWidget& parent, const char* objectName) { Find<QPushButton>(parent, objectName)->click(); }
static void Type(QWidget& parent, const char* objectName, const QString& text) {
    Find<QLineEdit>(parent, objectName)->setText(text);
}
static bool IsError(QLabel* label) { return !label->isHidden() && label->property("error").toBool(); }

// Chạy trigger() (mở hộp thoại modal bằng exec) và gọi handler(hộp thoại); handler phải đóng nó.
static void WithModal(const function<void(QWidget&)>& handler, const function<void()>& trigger) {
    bool ran = false;
    QTimer::singleShot(0, [&] {
        QWidget* w = QApplication::activeModalWidget();
        assert(w && "không có hộp thoại modal nào mở");
        handler(*w);
        ran = true;
    });
    trigger();
    assert(ran);
}

static void SaveShot(QWidget& w, const QString& name) {
    QString dir = qEnvironmentVariable("GYM_SHOT_DIR");
    if (dir.isEmpty()) return;
    QCoreApplication::processEvents();
    w.grab().save(QDir(dir).filePath(name + ".png"));
}

static void TestParseDecimal() {
    double v = 7;
    assert(ParseDecimal("0.5", v) && v == 0.5);
    assert(ParseDecimal(" 0,25 ", v) && v == 0.25);
    assert(!ParseDecimal("", v) && !ParseDecimal("abc", v) && !ParseDecimal("1,2,3", v));
    assert(!ParseDecimal("nan", v) && !ParseDecimal("inf", v));
    assert(v == 0.25);   // thất bại thì không đổi value
}

static void TestStatsPage() {
    ResetData();
    int T = ConvertToDays(today);
    for (int i = ConvertToDays("10_12_2026"); i <= T; i++) prefixSum[i] += 2;   // 2 khách ngày 10/12
    AddRegistration();                                                          // 1 khách hôm nay

    StatsPage page;
    page.resize(900, 600);
    page.show();
    auto* a = Find<QDateEdit>(page, "startDateEdit");
    auto* b = Find<QDateEdit>(page, "endDateEdit");
    auto* result = Label(page, "resultLabel");
    auto* status = Label(page, "statusLabel");
    auto compute = [&](QDate from, QDate to) {
        a->setDate(from);
        b->setDate(to);
        Click(page, "computeButton");
    };

    assert(a->date() == QDate(2026, 12, 1) && b->date() == QDate(2026, 12, 16));
    assert(result->isHidden() && status->isHidden());

    Click(page, "computeButton");
    assert(!result->isHidden() && result->text() == "Có 3 khách đăng ký từ 01/12/2026 đến 16/12/2026.");
    assert(status->isHidden());
    SaveShot(page, "b6_stats");

    compute(QDate(2026, 12, 16), QDate(2026, 12, 16));   // một ngày
    assert(result->text().startsWith("Có 1 khách"));
    compute(QDate(2000, 1, 1), QDate(2026, 12, 15));     // A là ngày đầu tiên
    assert(result->text().startsWith("Có 2 khách"));

    // Từng cờ lỗi của ComputeRegistered
    compute(QDate(1999, 12, 31), QDate(2026, 12, 16));   // badStart
    assert(result->isHidden() && IsError(status) && status->text() == "Ngày bắt đầu không hợp lệ");
    compute(QDate(2026, 12, 1), QDate(2026, 12, 17));    // badEnd
    assert(IsError(status) && status->text() == "Ngày kết thúc chỉ được tính đến ngày hôm nay");
    compute(QDate(1999, 1, 1), QDate(2027, 1, 1));       // badStart + badEnd
    assert(status->text() == "Ngày bắt đầu không hợp lệ\nNgày kết thúc chỉ được tính đến ngày hôm nay");
    SaveShot(page, "b6_stats_error");
    compute(QDate(2026, 12, 10), QDate(2026, 12, 5));    // badOrder
    assert(IsError(status) && status->text() == "Ngày nhập vào không hợp lệ");

    // Đổi ngày hoặc mở lại trang thì kết quả và lỗi cũ biến mất
    a->setDate(QDate(2026, 12, 2));
    assert(result->isHidden() && status->isHidden());
    compute(QDate(2026, 12, 1), QDate(2026, 12, 16));
    page.Refresh();
    assert(result->isHidden());

    if (!qEnvironmentVariable("GYM_SHOT_DIR").isEmpty()) {
        QCalendarWidget* calendar = a->calendarWidget();
        calendar->setParent(nullptr);
        calendar->resize(320, 260);
        calendar->show();
        SaveShot(*calendar, "b6_calendar");
        calendar->hide();
        calendar->setParent(a);
    }
}

static void TestExercisesPage() {
    ResetData();
    AddTestAdmin();
    ExercisesPage page("admin");
    page.resize(900, 600);
    page.show();
    auto* table = Find<QTableWidget>(page, "exerciseTable");
    auto* status = Label(page, "statusLabel");
    auto* edit = Find<QPushButton>(page, "editButton");
    auto* remove = Find<QPushButton>(page, "removeButton");

    assert(table->rowCount() == 0 && !edit->isEnabled() && !remove->isEnabled());
    assert(Label(page, "exerciseCountLabel")->text().contains("Chưa có bài tập nào"));

    // ---- Thêm: hủy thì không đổi gì ----
    WithModal([](QWidget& w) { Click(w, "secondaryButton"); }, [&] { Click(page, "addButton"); });
    assert(exercises.empty());

    // ---- Thêm: từng giới hạn bị chặn ngay trong hộp thoại, rồi nhập đúng ----
    assert(AddExercise("admin", "Yoga", 2.5, 1) == AdminError::OK);
    WithModal([](QWidget& dlg) {
        auto* err = Label(dlg, "errorLabel");
        auto rejected = [&](const QString& name, const QString& met, const QString& hours,
                            const QString& message) {
            Type(dlg, "exerciseNameEdit", name);
            Type(dlg, "metEdit", met);
            Type(dlg, "hoursEdit", hours);
            Click(dlg, "okButton");
            assert(dlg.isVisible() && !err->isHidden() && err->text().contains(message));
        };
        rejected("", "8", "0.5", "Nhập tên bài tập");
        rejected("   ", "8", "0.5", "Nhập tên bài tập");
        rejected("a|b", "8", "0.5", "không được chứa dấu |");
        rejected("0", "8", "0.5", "đúng bằng 0");
        rejected("Yoga", "8", "0.5", "Đã có bài tập tên này");
        rejected("Chạy bộ", "abc", "0.5", "MET phải là một số");
        rejected("Chạy bộ", "0", "0.5", "MET phải lớn hơn 0");
        rejected("Chạy bộ", "-1", "0.5", "MET phải lớn hơn 0");
        rejected("Chạy bộ", "30.1", "0.5", "không quá 30");
        rejected("Chạy bộ", "8", "", "Thời lượng phải là một số");
        rejected("Chạy bộ", "8", "0", "Thời lượng phải lớn hơn 0");
        rejected("Chạy bộ", "8", "24.5", "không quá 24");
        rejected("Chạy bộ", "8", "0.001", "ít nhất 1 phút");
        Type(dlg, "hoursEdit", "0,5");
        Click(dlg, "okButton");
    }, [&] { Click(page, "addButton"); });

    assert(exercises.size() == 2);
    int i = FindExercise("Chạy bộ");
    assert(i >= 0 && exercises[i].MET == 8 && exercises[i].hours == 0.5);
    assert(table->rowCount() == 2 && table->item(0, 0)->text() == "Chạy bộ");
    assert(table->item(0, 3)->text() == "30");
    assert(status->text() == "Đã thêm bài tập Chạy bộ." && !IsError(status));
    assert(edit->isEnabled() && remove->isEnabled());   // bài vừa thêm được chọn sẵn
    SaveShot(page, "b6_exercises");

    // ---- Sửa: điền sẵn, giới hạn và trùng tên vẫn áp ----
    WithModal([](QWidget& dlg) {
        assert(Find<QLineEdit>(dlg, "exerciseNameEdit")->text() == "Chạy bộ");
        Type(dlg, "exerciseNameEdit", "Yoga");
        Click(dlg, "okButton");
        assert(dlg.isVisible() && Label(dlg, "errorLabel")->text().contains("Đã có bài tập tên này"));
        Type(dlg, "exerciseNameEdit", "Chạy bộ");
        assert(Find<QLineEdit>(dlg, "metEdit")->text() == "8");
        assert(Find<QLineEdit>(dlg, "hoursEdit")->text() == "0.5");
        Type(dlg, "metEdit", "99");
        Click(dlg, "okButton");
        assert(dlg.isVisible() && Label(dlg, "errorLabel")->text().contains("không quá 30"));
        Type(dlg, "metEdit", "9,8");
        Type(dlg, "hoursEdit", "0.75");
        Click(dlg, "okButton");
    }, [&] { edit->click(); });
    i = FindExercise("Chạy bộ");
    assert(exercises[i].MET == 9.8 && exercises[i].hours == 0.75);
    assert(status->text() == "Đã cập nhật bài tập Chạy bộ.");

    // ---- Sửa rồi Lưu mà không gõ gì: giá trị lẻ không bị làm tròn ----
    assert(UpdateExercise("admin", "Chạy bộ", "Chạy bộ", 7.123456789, 0.333333333333) == AdminError::OK);
    page.Refresh();
    WithModal([](QWidget& dlg) { Click(dlg, "okButton"); }, [&] { edit->click(); });
    i = FindExercise("Chạy bộ");
    assert(exercises[i].MET == 7.123456789 && exercises[i].hours == 0.333333333333);

    // ---- Đổi tên rồi đổi lại ----
    for (const char* newName : {"Chạy dốc", "Chạy bộ"}) {
        WithModal([&](QWidget& dlg) {
            Type(dlg, "exerciseNameEdit", newName);
            Click(dlg, "okButton");
        }, [&] { edit->click(); });
        assert(FindExercise(newName) >= 0 && exercises.size() == 2);
        assert(status->text() == "Đã cập nhật bài tập " + QString(newName) + ".");
    }

    // ---- Xóa: Hủy thì giữ, xác nhận thì xóa ----
    WithModal([](QWidget& box) {
        auto* m = qobject_cast<QMessageBox*>(&box);
        assert(m && m->text().contains("Chạy bộ"));
        Click(box, "secondaryButton");
    }, [&] { remove->click(); });
    assert(FindExercise("Chạy bộ") >= 0);
    WithModal([](QWidget& box) { Click(box, "dangerButton"); }, [&] { remove->click(); });
    assert(FindExercise("Chạy bộ") == -1 && exercises.size() == 1);
    assert(table->rowCount() == 1 && !edit->isEnabled() && !remove->isEnabled());
    assert(status->text() == "Đã xóa bài tập Chạy bộ.");

    // ---- Nhân viên chỉ xem: không có nút Thêm, Sửa, Xóa ----
    string staffID = AddTestStaff("Tran Quan Ly");
    ExercisesPage readOnly(staffID);
    assert(!readOnly.findChild<QPushButton*>("addButton"));
    assert(!readOnly.findChild<QPushButton*>("editButton"));
    assert(!readOnly.findChild<QPushButton*>("removeButton"));
    assert(Find<QTableWidget>(readOnly, "exerciseTable")->rowCount() == 1);
    assert(Label(readOnly, "pageTitle")->text() == "Danh sách bài tập");
}

static void TestSuggestPage() {
    ResetData();
    AddTestAdmin();
    SuggestPage page(false);
    page.resize(900, 600);
    page.show();
    auto* empty = Label(page, "noExercisesLabel");
    auto* button = Find<QPushButton>(page, "suggestButton");
    auto* table = Find<QTableWidget>(page, "suggestTable");
    auto* total = Label(page, "resultLabel");
    auto* status = Label(page, "statusLabel");

    // ---- Chưa có bài tập: báo rõ, khóa nút; lời nhắn theo vai trò ----
    assert(!empty->isHidden() && empty->text().contains("Chưa có bài tập nào"));
    assert(empty->text().contains("liên hệ quản trị viên"));
    assert(!button->isEnabled() && table->isHidden());
    SaveShot(page, "b6_suggest_empty");
    SuggestPage adminPage(true);
    assert(Label(adminPage, "noExercisesLabel")->text().contains("trang Quản lý bài tập"));

    assert(AddExercise("admin", "Chạy bộ", 8, 0.5) == AdminError::OK);      // 30 phút
    assert(AddExercise("admin", "Đạp xe", 6, 0.5) == AdminError::OK);       // 30 phút
    assert(AddExercise("admin", "Bơi", 7, 0.75) == AdminError::OK);         // 45 phút, 315 kcal: thua Chạy bộ + Đạp xe (420)
    page.Refresh();
    assert(empty->isHidden() && button->isEnabled());

    auto suggest = [&](const QString& weight, const QString& minutes) {
        Type(page, "weightEdit", weight);
        Type(page, "minutesEdit", minutes);
        button->click();
    };
    for (const char* w : {"", "abc", "0", "-5", "301"}) {
        suggest(w, "60");
        assert(IsError(status) && status->text().contains("Cân nặng") && table->isHidden());
    }
    for (const char* m : {"", "abc", "0", "1441", "30.5"}) {
        suggest("60", m);
        assert(IsError(status) && status->text().contains("Thời gian") && table->isHidden());
    }

    // ---- Kết quả khớp GoiYBaiTap: 60 phút, 60 kg -> Chạy bộ + Đạp xe, dòng cuối là tổng ----
    suggest("60", "60");
    assert(!table->isHidden() && table->rowCount() == 3);
    assert(table->item(0, 0)->text() == "Chạy bộ" && table->item(0, 1)->text() == "30" &&
           table->item(0, 2)->text() == "240");
    assert(table->item(1, 0)->text() == "Đạp xe" && table->item(1, 2)->text() == "180");
    assert(table->item(2, 0)->text() == "Tổng" && table->item(2, 1)->text() == "60" &&
           table->item(2, 2)->text() == "420");
    assert(total->text() == "Tìm được 1 tổ hợp bài tập (420 kcal)");
    assert(Label(page, "combinationLabel")->text() == "Tổ hợp 1/1");
    assert(Find<QPushButton>(page, "nextButton")->isHidden());
    assert(status->isHidden());
    SaveShot(page, "b6_suggest");

    // Sửa ô nhập thì kết quả cũ ẩn đi
    Type(page, "minutesEdit", "6");
    assert(table->isHidden() && total->isHidden());

    // Không bài nào vừa thời gian
    suggest("60", "10");
    assert(table->isHidden() && status->text() == "Không tìm được bài tập nào trong 10 phút." && !IsError(status));
}

static void TestChangePasswordPage() {
    ResetData();
    string id = AddTestStaff("Tran Quan Ly");
    ChangePasswordPage page(id);
    page.resize(900, 600);
    page.show();
    auto* status = Label(page, "statusLabel");
    auto submit = [&](const QString& oldP, const QString& newP, const QString& again) {
        Type(page, "oldPasswordEdit", oldP);
        Type(page, "newPasswordEdit", newP);
        Type(page, "confirmPasswordEdit", again);
        Click(page, "changePasswordButton");
    };
    for (const char* name : {"oldPasswordEdit", "newPasswordEdit", "confirmPasswordEdit"})
        assert(Find<QLineEdit>(page, name)->echoMode() == QLineEdit::Password);

    submit("", "moi123", "moi123");
    assert(IsError(status) && status->text() == "Nhập mật khẩu cũ.");
    for (const char* bad : {"", "a|b", "0"}) {
        submit("NV001", bad, bad);
        assert(IsError(status) && status->text().contains("Mật khẩu mới không được"));
    }
    submit("NV001", "moi123", "moi124");
    assert(IsError(status) && status->text() == "Mật khẩu nhập lại không khớp.");
    submit("sai", "moi123", "moi123");
    assert(IsError(status) && status->text() == "Mật khẩu cũ sai.");
    assert(accounts.at(id).password == "NV001");

    submit("NV001", "moi123", "moi123");
    assert(accounts.at(id).password == "moi123");
    assert(status->text() == "Đã đổi mật khẩu." && !IsError(status));
    for (const char* name : {"oldPasswordEdit", "newPasswordEdit", "confirmPasswordEdit"})
        assert(Find<QLineEdit>(page, name)->text().isEmpty());
    SaveShot(page, "b6_password");

    Type(page, "oldPasswordEdit", "go do");
    page.Refresh();
    assert(Find<QLineEdit>(page, "oldPasswordEdit")->text().isEmpty() && status->isHidden());
}

static void TestMainWindowIntegration() {
    ResetData();
    string staffID = AddTestStaff("Tran Quan Ly");
    AddTestAdmin();
    {
        MainWindow staff(staffID);
        auto* list = staff.findChild<ExercisesPage*>();
        assert(list && !list->findChild<QPushButton*>("addButton"));
    }
    {
        MainWindow admin("admin");
        admin.show();
        auto* stack = Find<QStackedWidget>(admin, "pageStack");
        assert(stack->count() == 11);
        assert(qobject_cast<StatsPage*>(stack->widget(4)));
        auto* exercisesPage = qobject_cast<ExercisesPage*>(stack->widget(7));
        auto* suggest = qobject_cast<SuggestPage*>(stack->widget(9));
        auto* password = qobject_cast<ChangePasswordPage*>(stack->widget(10));
        assert(exercisesPage && suggest && password);

        // Bài tập thêm ở trang Quản lý thì trang Gợi ý dùng được ngay khi chuyển sang
        auto nav = admin.findChildren<QPushButton*>("navButton");
        nav[7]->click();
        WithModal([](QWidget& dlg) {
            Type(dlg, "exerciseNameEdit", "Nhảy dây");
            Type(dlg, "metEdit", "11");
            Type(dlg, "hoursEdit", "0.25");
            Click(dlg, "okButton");
        }, [&] { Click(*exercisesPage, "addButton"); });
        nav[9]->click();
        assert(Find<QPushButton>(*suggest, "suggestButton")->isEnabled());

        nav[10]->click();
        Type(*password, "oldPasswordEdit", "admin123");
        Type(*password, "newPasswordEdit", "bimat");
        Type(*password, "confirmPasswordEdit", "bimat");
        Click(*password, "changePasswordButton");
        admin.close();   // đóng phiên: SaveAll
    }

    // Nạp lại từ file: bài tập và mật khẩu mới còn nguyên
    exercises.clear();
    accounts.clear();
    LoadExercises();
    LoadAccounts();
    assert(FindExercise("Nhảy dây") >= 0);
    Role role;
    assert(CheckLogin("admin", "bimat", role) == LoginResult::OK && CheckLogin("admin", "admin123", role) != LoginResult::OK);

    // Hội viên chỉ có hai trang chung
    today = "16_12_2026";
    assert(AddCustomer("Nguyen Van An", "0901", "1M"));
    MainWindow member("KH000001");
    assert(member.findChild<SuggestPage*>() && member.findChild<ChangePasswordPage*>());
    assert(!member.findChild<StatsPage*>() && !member.findChild<ExercisesPage*>());
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);

    // Các cửa sổ gọi SaveAll khi đóng: ghi vào thư mục tạm, không đụng data/ thật.
    dataDir = (fs::temp_directory_path() / "gym_test_gui_tools").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    TestParseDecimal();
    TestStatsPage();
    TestExercisesPage();
    TestSuggestPage();
    TestChangePasswordPage();
    TestMainWindowIntegration();

    fs::remove_all(dataDir);
    cout << "test_gui_tools: OK\n";
    return 0;
}
