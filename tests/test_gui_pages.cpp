// Test các trang của phần gui (B4): Quản lý khách hàng, Gia hạn trực tiếp, hàm hỗ trợ văn bản.
// Chạy với platform "offscreen"; hộp thoại modal được điều khiển trong cùng tiến trình bằng
// QTimer, không giả lập phím hay chuột trên màn hình thật.
#undef NDEBUG
#include <cassert>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTimer>

#include "test_helpers.h"
#include "customer_dialog.h"
#include "customers.h"
#include "customers_page.h"
#include "date_format.h"
#include "date_utils.h"
#include "exercises.h"
#include "expiry_delegate.h"
#include "globals.h"
#include "gui_app.h"
#include "main_window.h"
#include "registrations.h"
#include "renew_page.h"
#include "renewal.h"
#include "storage.h"
#include "suggest_page.h"
#include "text_utils.h"

using namespace std;
namespace fs = std::filesystem;

static int T;   // hôm nay, số ngày kể từ 1_1_2000

// Chạy trigger() (mở một hộp thoại modal bằng exec) và, khi vòng lặp sự kiện của hộp thoại chạy,
// gọi handler(widget modal). handler phải đóng hộp thoại (bấm nút).
static void WithModal(const function<void(QWidget*)>& handler, const function<void()>& trigger) {
    bool ran = false;
    QTimer::singleShot(0, [&] {
        QWidget* w = QApplication::activeModalWidget();
        assert(w && "không có hộp thoại modal nào mở");
        handler(w);
        ran = true;
    });
    trigger();
    assert(ran);
}

// Có GYM_SHOT_DIR thì lưu ảnh hộp thoại (xem giao diện, ảnh cho báo cáo).
static void SaveDialogShot(QWidget* w, const QString& name) {
    QString dir = qEnvironmentVariable("GYM_SHOT_DIR");
    if (dir.isEmpty()) return;
    QCoreApplication::processEvents();
    w->grab().save(QDir(dir).filePath(name + ".png"));
}

static QPushButton* Button(QWidget* parent, const char* objectName) {
    auto* b = parent->findChild<QPushButton*>(objectName);
    assert(b);
    return b;
}

// Năm khách mẫu với hạn khác nhau quanh hôm nay.
static void ResetData() {
    customers.clear(); accounts.clear(); staffs.clear(); gymPackages.clear();
    renewRequests.clear();
    while (!renewQueue.empty()) renewQueue.pop();
    expiryHeap = {};
    prefixSum.clear();
    customerCounter = staffCounter = 0;
    today = GetToday();
    T = ConvertToDays(today);
    gymPackages["1M"] = {"1M", "Goi 1 thang", 30, 300000};
    gymPackages["3M"] = {"3M", "Goi 3 thang", 90, 800000};
    struct Row { const char* id; const char* name; const char* phone; int offset; };
    const Row rows[] = {
        {"KH000001", "Nguyễn Văn An", "0901", 3},       // sắp hết hạn
        {"KH000002", "Trần Thị Bình", "", 90},          // còn lâu, không có SĐT
        {"KH000003", "Lê Đức Cường", "0903", -4},       // đã hết hạn
        {"KH000004", "Phạm Đình Dũng", "0904", 0},      // hết hạn hôm nay (sắp hết hạn)
        {"KH000005", "Hoàng Văn Em", "0905", 8},        // còn 8 ngày: chưa tới ngưỡng cảnh báo
    };
    for (const Row& r : rows) {
        string expiry = ToDateString(T + r.offset);
        customers[r.id] = {r.id, r.name, r.phone, ToDateString(T - 100), expiry};
        accounts[r.id] = {r.id, r.id, Role::MEMBER};
        expiryHeap.push({T + r.offset, r.id});
    }
    customerCounter = 5;
}

static int RowOf(QTableWidget* table, const QString& id) {
    for (int r = 0; r < table->rowCount(); r++)
        if (table->item(r, 0)->text() == id) return r;
    return -1;
}

static void TestTextUtils() {
    assert(FoldForSearch("Nguyễn Văn Đức") == "nguyen van duc");
    assert(FoldForSearch("đặng HÀ") == "dang ha");
    assert(FoldForSearch("KH000001") == "kh000001");
    assert(FoldForSearch("").isEmpty());
    assert(FormatPrice(300000) == "300.000 VNĐ");
    assert(FormatPrice(4000000) == "4.000.000 VNĐ");
    assert(FormatPrice(999) == "999 VNĐ");
    assert(FormatPrice(0) == "0 VNĐ");
    assert(ExpiryStatusText(23) == "Còn 23 ngày");
    assert(ExpiryStatusText(0) == "Hết hạn hôm nay");
    assert(ExpiryStatusText(-5) == "Đã hết hạn 5 ngày");
}

static void TestCustomersPage(const QString& shotDir) {
    ResetData();
    CustomersPage page;
    page.resize(900, 600);
    page.show();
    auto* table = page.findChild<QTableWidget*>("customerTable");
    auto* search = page.findChild<QLineEdit*>("searchEdit");
    auto* status = page.findChild<QLabel*>("statusLabel");
    auto* addBtn = Button(&page, "addButton");
    auto* editBtn = Button(&page, "editButton");
    auto* removeBtn = Button(&page, "removeButton");
    assert(table && search && status);

    // ---- Bảng: cột, thứ tự theo mã, nội dung ----
    assert(table->columnCount() == 6);
    QStringList headers;
    for (int c = 0; c < 6; c++) headers << table->horizontalHeaderItem(c)->text();
    assert((headers == QStringList{"Mã", "Họ tên", "SĐT", "Ngày đăng ký", "Ngày hết hạn", "Trạng thái"}));
    assert(table->rowCount() == 5);
    for (int r = 0; r < 5; r++)
        assert(table->item(r, 0)->text() == QString("KH00000%1").arg(r + 1));
    assert(table->item(0, 1)->text() == "Nguyễn Văn An" && table->item(0, 2)->text() == "0901");
    assert(table->item(1, 2)->text() == "(không có)");
    assert(table->item(0, 3)->text() == ToDisplayDate(ToDateString(T - 100)));
    assert(table->item(0, 4)->text() == ToDisplayDate(ToDateString(T + 3)));
    assert(table->item(0, 5)->text() == "Còn 3 ngày");
    assert(table->item(1, 5)->text() == "Còn 90 ngày");
    assert(table->item(2, 5)->text() == "Đã hết hạn 4 ngày");
    assert(table->item(3, 5)->text() == "Hết hạn hôm nay");
    assert(table->item(4, 5)->text() == "Còn 8 ngày");
    assert(page.findChild<QLabel*>("hintLabel")->text().contains("Hiển thị 5 / 5"));

    // ---- Màu cảnh báo: chỉ thẻ còn 0..7 ngày (KH000001, KH000004) ----
    for (int r = 0; r < 5; r++) {
        bool soon = (r == 0 || r == 3);
        for (int c = 0; c < 6; c++) {
            QBrush bg = table->item(r, c)->background();
            if (soon) {
                assert(bg.style() != Qt::NoBrush);
                assert(bg.color().red() == 0xdc && bg.color().green() == 0x26 && bg.color().blue() == 0x26);
                assert(bg.color().alpha() > 0 && bg.color().alpha() < 255);
                assert(table->item(r, c)->foreground().color() == QColor("#dc2626"));
            } else {
                assert(bg.style() == Qt::NoBrush);
            }
        }
    }
    assert(table->item(2, 1)->foreground().color() == QColor("#6b7280"));   // thẻ hết hạn: chữ mờ
    assert(table->item(1, 5)->foreground().color() == QColor("#65a30d"));   // trạng thái còn hạn: xanh lá
    assert(table->item(0, 5)->font().bold() && !table->item(4, 5)->font().bold());

    // ---- Dòng sắp hết hạn khi được chọn: chữ vẫn đỏ, không đổi sang màu chữ chọn ----
    {
        auto count = [&](int row, const QColor& color) {
            QCoreApplication::processEvents();
            QRect rect = table->visualItemRect(table->item(row, 1));   // cột họ tên
            QImage img = table->viewport()->grab(rect).toImage();
            int n = 0;
            for (int y = 0; y < img.height(); y++)
                for (int x = 0; x < img.width(); x++) {
                    QColor p = img.pixelColor(x, y);
                    if (abs(p.red() - color.red()) < 24 && abs(p.green() - color.green()) < 24 &&
                        abs(p.blue() - color.blue()) < 24)
                        n++;
                }
            return n;
        };
        const QColor red("#dc2626"), navy("#172554"), selected("#dbeafe");
        table->selectRow(0);                                        // KH000001: sắp hết hạn
        SaveDialogShot(&page, "b5_selected_soon");
        assert(count(0, red) > 0);
        assert(count(0, navy) == 0);
        assert(count(0, ExpiryDelegate::SelectedBackground()) > 500);
        table->selectRow(1);                                        // KH000002: dòng thường
        assert(count(1, selected) > 500 && count(1, navy) > 0 && count(1, red) == 0);
        table->clearSelection();
    }

    // ---- Chọn dòng bật nút Sửa, Xóa ----
    assert(!editBtn->isEnabled() && !removeBtn->isEnabled());
    table->selectRow(1);
    assert(editBtn->isEnabled() && removeBtn->isEnabled());
    table->clearSelection();
    assert(!editBtn->isEnabled() && !removeBtn->isEnabled());

    // ---- Tìm theo mã hoặc tên, không phân biệt hoa thường và dấu ----
    search->setText("nguyen");
    assert(table->rowCount() == 1 && table->item(0, 0)->text() == "KH000001");
    search->setText("ĐỨC");                       // "Lê Đức Cường"
    assert(table->rowCount() == 1 && table->item(0, 0)->text() == "KH000003");
    search->setText("kh00000");
    assert(table->rowCount() == 5);
    search->setText("KH000004");
    assert(table->rowCount() == 1 && table->item(0, 1)->text() == "Phạm Đình Dũng");
    search->setText("khongco");
    assert(table->rowCount() == 0);
    assert(page.findChild<QLabel*>("hintLabel")->text().contains("Không có khách nào khớp"));
    search->setText("  van  ");                    // "Nguyễn Văn An", "Hoàng Văn Em" (cắt khoảng trắng)
    assert(table->rowCount() == 2);
    table->selectRow(1);                          // KH000005
    search->setText("");
    assert(table->rowCount() == 5);
    assert(table->selectedItems().first()->row() == 4);   // lọc xong vẫn giữ khách đã chọn
    table->clearSelection();

    // ---- Thêm: hủy thì không đổi gì ----
    WithModal([](QWidget* w) { Button(w, "secondaryButton")->click(); }, [&] { addBtn->click(); });
    assert(customers.size() == 5 && customerCounter == 5);

    // ---- Thêm: dữ liệu sai thì báo lỗi trong hộp thoại và không đóng ----
    search->setText("nguyen");
    WithModal([](QWidget* w) {
        auto* dlg = qobject_cast<CustomerDialog*>(w);
        assert(dlg && dlg->windowTitle() == "Thêm khách hàng");
        auto* err = dlg->findChild<QLabel*>("errorLabel");
        Button(dlg, "okButton")->click();                           // họ tên trống
        assert(dlg->isVisible() && !err->isHidden() && err->text().contains("Nhập họ tên"));
        SaveDialogShot(dlg, "b4_dialog_add_error");
        dlg->findChild<QLineEdit*>("nameEdit")->setText("A|B");
        Button(dlg, "okButton")->click();
        assert(dlg->isVisible() && err->text().contains("Họ tên"));
        dlg->findChild<QLineEdit*>("nameEdit")->setText("Võ Thị Hoa");
        dlg->findChild<QLineEdit*>("phoneEdit")->setText("0");      // SĐT đúng "0" bị cấm
        Button(dlg, "okButton")->click();
        assert(dlg->isVisible() && err->text().contains("SĐT"));
        dlg->findChild<QLineEdit*>("phoneEdit")->setText("0909 123");
        auto* pkg = dlg->findChild<QComboBox*>("packageCombo");
        assert(pkg->count() == 2 && pkg->itemData(0).toString() == "1M" && pkg->itemData(1).toString() == "3M");
        pkg->setCurrentIndex(1);                                    // gói 3 tháng
        Button(dlg, "okButton")->click();                           // hợp lệ: đóng
    }, [&] { addBtn->click(); });

    // ---- Thêm thành công ----
    assert(customers.size() == 6 && customerCounter == 6);
    const Customer& added = customers.at("KH000006");
    assert(added.name == "Võ Thị Hoa" && added.phone == "0909 123");
    assert(added.registerDate == today && added.expiryDate == ToDateString(T + 90));
    assert(accounts.at("KH000006").password == "KH000006" && accounts.at("KH000006").role == Role::MEMBER);
    assert(ComputeRegistered(today, today).count == 1);          // AddRegistration đã chạy
    assert(search->text().isEmpty() && table->rowCount() == 6);  // ô tìm được xóa để khách mới hiện ra
    int newRow = RowOf(table, "KH000006");
    assert(newRow == 5 && !table->selectedItems().isEmpty() && table->selectedItems().first()->row() == newRow);
    assert(table->item(newRow, 5)->text() == "Còn 90 ngày");
    assert(!status->isHidden() && status->text().contains("Đã thêm khách KH000006") &&
           status->text().contains(ToDisplayDate(ToDateString(T + 90))));
    assert(status->property("error").toBool() == false);

    // ---- Sửa: hộp thoại điền sẵn, đổi tên và SĐT ----
    table->selectRow(RowOf(table, "KH000002"));
    WithModal([](QWidget* w) {
        auto* dlg = qobject_cast<CustomerDialog*>(w);
        assert(dlg && dlg->windowTitle().contains("KH000002"));
        assert(dlg->findChild<QLabel*>("customerIdLabel")->text() == "KH000002");
        assert(dlg->findChild<QLineEdit*>("nameEdit")->text() == "Trần Thị Bình");
        assert(dlg->findChild<QLineEdit*>("phoneEdit")->text().isEmpty());
        assert(dlg->findChild<QComboBox*>("packageCombo") == nullptr);   // sửa không chọn gói
        dlg->findChild<QLineEdit*>("nameEdit")->setText("  Trần Thị Bình Mới ");
        dlg->findChild<QLineEdit*>("phoneEdit")->setText("0911");
        Button(dlg, "okButton")->click();
    }, [&] { editBtn->click(); });
    assert(customers.at("KH000002").name == "Trần Thị Bình Mới" && customers.at("KH000002").phone == "0911");
    assert(customers.at("KH000002").expiryDate == ToDateString(T + 90));     // hạn không đổi
    assert(table->item(RowOf(table, "KH000002"), 1)->text() == "Trần Thị Bình Mới");
    assert(table->item(RowOf(table, "KH000002"), 2)->text() == "0911");
    assert(status->text().contains("Đã cập nhật khách KH000002"));
    assert(!table->selectedItems().isEmpty());                               // vẫn chọn dòng đó

    // ---- Sửa: tên sai hoặc trống thì báo lỗi; để trống SĐT thì xóa SĐT ----
    table->selectRow(RowOf(table, "KH000001"));
    WithModal([](QWidget* w) {
        auto* dlg = qobject_cast<CustomerDialog*>(w);
        dlg->findChild<QLineEdit*>("nameEdit")->setText("0");
        Button(dlg, "okButton")->click();
        assert(dlg->isVisible() && !dlg->findChild<QLabel*>("errorLabel")->isHidden());
        dlg->findChild<QLineEdit*>("nameEdit")->setText("   ");
        Button(dlg, "okButton")->click();
        assert(dlg->isVisible() && dlg->findChild<QLabel*>("errorLabel")->text().contains("Nhập họ tên"));
        dlg->findChild<QLineEdit*>("nameEdit")->setText("Nguyễn Văn An");
        dlg->findChild<QLineEdit*>("phoneEdit")->clear();
        Button(dlg, "okButton")->click();
    }, [&] { editBtn->click(); });
    assert(customers.at("KH000001").phone.empty() && customers.at("KH000001").name == "Nguyễn Văn An");
    assert(table->item(RowOf(table, "KH000001"), 2)->text() == "(không có)");
    assert(status->text().contains("Đã cập nhật khách KH000001"));

    // ---- Sửa: bấm Lưu mà không đổi gì ----
    WithModal([](QWidget* w) { Button(w, "okButton")->click(); }, [&] { editBtn->click(); });
    assert(customers.at("KH000001").phone.empty() && customers.at("KH000001").name == "Nguyễn Văn An");
    assert(status->text().contains("không có thay đổi"));

    // ---- Sửa: hủy; nhấp đúp một dòng cũng mở hộp thoại sửa ----
    table->selectRow(RowOf(table, "KH000005"));
    WithModal([](QWidget* w) {
        auto* dlg = qobject_cast<CustomerDialog*>(w);
        assert(dlg && dlg->windowTitle().contains("KH000005"));
        dlg->findChild<QLineEdit*>("nameEdit")->setText("Doi ten");
        Button(dlg, "secondaryButton")->click();
    }, [&] { emit table->cellDoubleClicked(RowOf(table, "KH000005"), 0); });
    assert(customers.at("KH000005").name == "Hoàng Văn Em");

    // ---- Xóa: có hộp thoại xác nhận; Hủy thì giữ nguyên ----
    size_t before = customers.size();
    int registeredBefore = ComputeRegistered(today, today).count;
    table->selectRow(RowOf(table, "KH000003"));
    WithModal([](QWidget* w) {
        auto* box = qobject_cast<QMessageBox*>(w);
        assert(Button(w, "dangerButton")->property("variant") == "danger");      // Xóa: màu hồng
        assert(!Button(w, "secondaryButton")->property("variant").isValid());   // Hủy: nút thường
        assert(box && box->text().contains("KH000003") && box->text().contains("Lê Đức Cường"));
        assert(!box->text().contains("yêu cầu gia hạn chờ duyệt"));
        Button(box, "secondaryButton")->click();                    // Hủy
    }, [&] { removeBtn->click(); });
    assert(customers.size() == before && customers.count("KH000003") && accounts.count("KH000003"));

    // ---- Xóa: xác nhận, khách có yêu cầu chờ thì hộp thoại nói rõ ----
    assert(SendRenewRequest("KH000004", "1M"));
    table->selectRow(RowOf(table, "KH000004"));
    WithModal([](QWidget* w) {
        auto* box = qobject_cast<QMessageBox*>(w);
        assert(box && box->text().contains("yêu cầu gia hạn chờ duyệt"));
        SaveDialogShot(box, "b4_confirm_remove");
        Button(box, "dangerButton")->click();                       // Xóa
    }, [&] { removeBtn->click(); });
    assert(customers.size() == before - 1 && !customers.count("KH000004") && !accounts.count("KH000004"));
    assert(table->rowCount() == (int)customers.size() && RowOf(table, "KH000004") == -1);
    assert(status->text().contains("Đã xóa khách KH000004") && status->property("error").toBool() == false);
    assert(!editBtn->isEnabled() && !removeBtn->isEnabled());       // không còn dòng nào được chọn
    assert(ComputeRegistered(today, today).count == registeredBefore);    // prefixSum giữ nguyên (lịch sử)
    assert(renewRequests.count("KH000004") == 1);                   // yêu cầu để lại, duyệt tới thì bị bỏ

    // ---- Refresh đọc lại dữ liệu đổi ở nơi khác và giữ dòng đang chọn ----
    table->selectRow(RowOf(table, "KH000005"));
    customers["KH000005"].name = "Hoàng Văn Em (đổi)";
    customers.erase("KH000001");
    page.Refresh();
    assert(RowOf(table, "KH000001") == -1);
    assert(table->item(RowOf(table, "KH000005"), 1)->text() == "Hoàng Văn Em (đổi)");
    assert(!table->selectedItems().isEmpty() &&
           table->item(table->selectedItems().first()->row(), 0)->text() == "KH000005");

    if (!shotDir.isEmpty()) {
        ResetData();
        page.Refresh();
        page.findChild<QLineEdit*>("searchEdit")->clear();
        table->selectRow(1);
        QCoreApplication::processEvents();
        page.grab().save(QDir(shotDir).filePath("b4_customers.png"));
    }
}

static void TestRenewPage(const QString& shotDir) {
    ResetData();
    RenewPage page;
    page.resize(900, 600);
    page.show();
    auto* search = page.findChild<QLineEdit*>("renewSearchEdit");
    auto* customerCombo = page.findChild<QComboBox*>("customerCombo");
    auto* packageCombo = page.findChild<QComboBox*>("packageCombo");
    auto* confirm = page.findChild<QPushButton*>("confirmRenewButton");
    auto* current = page.findChild<QLabel*>("currentExpiryLabel");
    auto* newExpiry = page.findChild<QLabel*>("newExpiryLabel");
    auto* note = page.findChildren<QLabel*>("hintLabel").last();
    auto* status = page.findChild<QLabel*>("statusLabel");
    assert(search && customerCombo && packageCombo && confirm && current && newExpiry && status);

    // ---- Trạng thái đầu: chưa chọn gì ----
    assert(customerCombo->count() == 5 && customerCombo->currentIndex() == -1);
    assert(customerCombo->itemText(0) == "KH000001 - Nguyễn Văn An");
    assert(packageCombo->count() == 2 && packageCombo->currentIndex() == -1);
    assert(packageCombo->itemData(0).toString() == "1M" && packageCombo->itemData(1).toString() == "3M");
    assert(packageCombo->itemText(1).contains("90 ngày") && packageCombo->itemText(1).contains("800.000 VNĐ"));
    assert(!confirm->isEnabled());
    assert(newExpiry->text().contains("-"));

    // ---- Lọc khách theo mã hoặc tên (không dấu); một khách khớp thì tự chọn ----
    search->setText("khongco");
    assert(customerCombo->count() == 0 && customerCombo->placeholderText().contains("Không có khách nào khớp"));
    search->setText("duc");                                  // Lê Đức Cường, hết hạn 4 ngày trước
    assert(customerCombo->count() == 1 && customerCombo->currentIndex() == 0);
    assert(current->text() == "Hạn hiện tại: " + ToDisplayDate(ToDateString(T - 4)) + " (Đã hết hạn 4 ngày)");
    assert(!confirm->isEnabled());                           // chưa chọn gói

    // ---- Thẻ đã hết hạn: tính từ hôm nay ----
    packageCombo->setCurrentIndex(packageCombo->findData("1M"));
    assert(newExpiry->text() == "Hạn mới dự kiến: " + ToDisplayDate(ToDateString(T + 30)));
    assert(note->text().contains("từ hôm nay") && note->text().contains(ToDisplayDate(today)));
    assert(confirm->isEnabled());
    assert(customers.at("KH000003").expiryDate == ToDateString(T - 4));   // xem trước không đổi dữ liệu

    // ---- Thẻ còn hạn: cộng nối tiếp ----
    search->setText("an");                                   // nhiều khách khớp ("van", "tran"...): chọn KH000001 trong danh sách
    int idx = customerCombo->findData("KH000001");
    assert(idx >= 0);
    customerCombo->setCurrentIndex(idx);
    assert(current->text().contains("Còn 3 ngày"));
    assert(newExpiry->text() == "Hạn mới dự kiến: " + ToDisplayDate(ToDateString(T + 3 + 30)));
    assert(note->text().contains("nối tiếp"));
    packageCombo->setCurrentIndex(packageCombo->findData("3M"));
    string preview = PreviewRenewal("KH000001", "3M");
    assert(preview == ToDateString(T + 3 + 90));
    assert(newExpiry->text() == "Hạn mới dự kiến: " + ToDisplayDate(preview));

    // ---- Xác nhận: hạn thật bằng hạn đã xem trước; gói về chưa chọn để không bấm nhầm hai lần ----
    size_t heapBefore = expiryHeap.size();
    confirm->click();
    assert(customers.at("KH000001").expiryDate == preview);
    assert(expiryHeap.size() == heapBefore + 1);             // RenewPackage đẩy phần tử mới vào heap
    assert(!status->isHidden() && status->property("error").toBool() == false);
    assert(status->text().contains("Đã gia hạn gói 3M cho KH000001") &&
           status->text().contains(ToDisplayDate(preview)));
    assert(packageCombo->currentIndex() == -1 && !confirm->isEnabled());
    assert(current->text().contains(ToDisplayDate(preview)));           // khung hiện hạn mới
    confirm->click();                                        // nút đã tắt: bấm thêm cũng không gia hạn tiếp
    assert(customers.at("KH000001").expiryDate == preview);

    // ---- Khách bị xóa ở nơi khác: Refresh bỏ khỏi danh sách ----
    search->setText("");
    customerCombo->setCurrentIndex(customerCombo->findData("KH000002"));
    assert(status->isHidden());                              // đổi khách thì thông báo cũ ẩn đi
    packageCombo->setCurrentIndex(0);
    assert(confirm->isEnabled());
    customers.erase("KH000002");
    page.Refresh();
    assert(customerCombo->findData("KH000002") == -1 && customerCombo->currentIndex() == -1);
    assert(packageCombo->currentIndex() == 0 && !confirm->isEnabled());   // gói giữ nguyên, khách thì chưa chọn

    // ---- Khách bị xóa giữa lúc xem trước và bấm xác nhận: báo lỗi, không đổi gì ----
    customerCombo->setCurrentIndex(customerCombo->findData("KH000005"));
    assert(confirm->isEnabled());
    customers.erase("KH000005");
    confirm->click();
    assert(!customers.count("KH000005"));
    assert(status->property("error").toBool() == true && status->text().contains("không còn tồn tại"));
    assert(customerCombo->findData("KH000005") == -1 && !confirm->isEnabled());   // đã đọc lại danh sách

    if (!shotDir.isEmpty()) {
        ResetData();
        page.Refresh();
        search->setText("an");
        customerCombo->setCurrentIndex(customerCombo->findData("KH000001"));
        packageCombo->setCurrentIndex(packageCombo->findData("3M"));
        QCoreApplication::processEvents();
        page.grab().save(QDir(shotDir).filePath("b4_renew.png"));
    }
}

static void TestSuggestPage() {
    for (bool isStaff : {true, false}) {
        exercises = {{"Kettlebell", 9.8, 0.25}, {"Burpee", 9.8, 0.25}, {"Running", 9.8, 0.5}};
        SuggestPage page(isStaff);
        page.resize(900, 600);
        page.show();
        auto* weight = page.findChild<QLineEdit*>("weightEdit");
        auto* minutes = page.findChild<QLineEdit*>("minutesEdit");
        auto* suggest = Button(&page, "suggestButton");
        auto* next = Button(&page, "nextButton");
        auto* summary = page.findChild<QLabel*>("resultLabel");
        auto* index = page.findChild<QLabel*>("combinationLabel");
        auto* table = page.findChild<QTableWidget*>("suggestTable");
        auto* status = page.findChild<QLabel*>("statusLabel");
        assert(weight && minutes && summary && index && table && status);

        auto shows = [&](const QString& position, const QString& first) {
            assert(!table->isHidden() && table->rowCount() == 3);
            assert(!index->isHidden() && index->text() == position);
            assert(table->item(0, 0)->text() == first);
            assert(table->item(0, 1)->text() == "15" && table->item(0, 2)->text() == "147");
            assert(table->item(1, 0)->text() == "Running");
            assert(table->item(1, 1)->text() == "30" && table->item(1, 2)->text() == "294");
            assert(table->item(2, 0)->text() == "Tổng");
            assert(table->item(2, 1)->text() == "45" && table->item(2, 2)->text() == "441");
        };

        assert(next->isHidden() && table->isHidden());
        weight->setText("60");
        minutes->setText("45");
        suggest->click();
        assert(!summary->isHidden() && summary->text() == "Tìm được 2 tổ hợp bài tập (441 kcal)");
        assert(!next->isHidden() && next->isEnabled() && next->text() == "Hiển thị kết quả khác");
        shows("Tổ hợp 1/2", "Kettlebell");
        SaveDialogShot(&page, "suggest_two_combinations");
        next->click();
        shows("Tổ hợp 2/2", "Burpee");
        next->click();                              // hết thì quay về tổ hợp đầu
        shows("Tổ hợp 1/2", "Kettlebell");

        // Bấm gợi ý lại khi đang xem tổ hợp 2: bắt đầu lại từ tổ hợp 1
        next->click();
        suggest->click();
        shows("Tổ hợp 1/2", "Kettlebell");

        // Đổi số phút: kết quả cũ biến mất; kết quả mới chỉ có 1 tổ hợp thì không có nút
        next->click();
        minutes->setText("60");
        assert(table->isHidden() && next->isHidden() && index->isHidden() && summary->isHidden());
        suggest->click();
        assert(summary->text() == "Tìm được 1 tổ hợp bài tập (588 kcal)");
        assert(index->text() == "Tổ hợp 1/1" && next->isHidden());

        // Đổi cân nặng cũng làm mới
        weight->setText("70");
        assert(table->isHidden() && summary->isHidden());

        // Không tìm được tổ hợp nào
        minutes->setText("10");
        suggest->click();
        assert(table->isHidden() && next->isHidden() && summary->isHidden());
        assert(!status->isHidden() && status->text() == "Không tìm được bài tập nào trong 10 phút.");
    }
    exercises.clear();
}

static void TestMainWindowIntegration(const QString& shotDir) {
    ResetData();
    string staffID = AddTestStaff("Tran Quan Ly");
    MainWindow staffWindow(staffID);
    staffWindow.show();
    auto* stack = staffWindow.findChild<QStackedWidget*>("pageStack");
    assert(qobject_cast<CustomersPage*>(stack->widget(0)));
    assert(qobject_cast<RenewPage*>(stack->widget(1)));

    // Thêm khách "ở nơi khác": bấm sang trang Gia hạn thì danh sách khách được đọc lại
    auto navButtons = staffWindow.findChildren<QPushButton*>("navButton");
    assert(navButtons.size() >= 2 && navButtons[0]->text() == "Quản lý khách hàng" &&
           navButtons[1]->text() == "Gia hạn trực tiếp");
    auto* renewPage = qobject_cast<RenewPage*>(stack->widget(1));
    auto* combo = renewPage->findChild<QComboBox*>("customerCombo");
    assert(combo->findData("KH000006") == -1);
    assert(CreateCustomer("Khach Moi", "", "1M") == "KH000006");
    navButtons[1]->click();
    assert(stack->currentIndex() == 1 && combo->findData("KH000006") >= 0);

    // Quay lại trang khách: khách mới đã có trong bảng
    auto* customersPage = qobject_cast<CustomersPage*>(stack->widget(0));
    auto* table = customersPage->findChild<QTableWidget*>("customerTable");
    assert(table->rowCount() == 5);                           // chưa đọc lại
    navButtons[0]->click();
    assert(stack->currentIndex() == 0 && table->rowCount() == 6);

    if (!shotDir.isEmpty()) {
        table->selectRow(0);
        QCoreApplication::processEvents();
        staffWindow.grab().save(QDir(shotDir).filePath("b4_main_customers.png"));
        navButtons[1]->click();
        QCoreApplication::processEvents();
        staffWindow.grab().save(QDir(shotDir).filePath("b4_main_renew.png"));
    }

    // Hội viên không có hai trang này
    MainWindow memberWindow("KH000001");
    assert(memberWindow.findChild<CustomersPage*>() == nullptr);
    assert(memberWindow.findChild<RenewPage*>() == nullptr);
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ApplyAppStyle(app);
    QString shotDir = qEnvironmentVariable("GYM_SHOT_DIR");

    // Các cửa sổ gọi SaveAll khi đóng: ghi vào thư mục tạm, không đụng data/ thật.
    dataDir = (fs::temp_directory_path() / "gym_test_gui_pages").string();
    fs::remove_all(dataDir);
    fs::create_directories(dataDir);

    TestTextUtils();
    TestCustomersPage(shotDir);
    TestRenewPage(shotDir);
    TestSuggestPage();
    TestMainWindowIntegration(shotDir);

    fs::remove_all(dataDir);
    cout << "test_gui_pages: OK\n";
    return 0;
}
