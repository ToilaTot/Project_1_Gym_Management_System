#undef NDEBUG
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "input.h"

using namespace std;

static void Feed(istringstream& in, const string& text) {
    in.clear();
    in.str(text);
}

static void OnExit() { cout << "test_input: EOF thoat dung (exit 0)\n"; }

int main() {
    istringstream in;
    ostringstream out;
    streambuf* oldIn = cin.rdbuf(in.rdbuf());
    streambuf* oldOut = cout.rdbuf(out.rdbuf());   // giấu thông báo hỏi lại

    // ReadLine: giữ nguyên cả dòng, kể cả dòng rỗng
    Feed(in, "Nguyen Van A\n\n");
    assert(ReadLine("> ") == "Nguyen Van A");
    assert(ReadLine("> ") == "");

    // ReadInt: sai thì hỏi lại
    Feed(in, "abc\n12x\n\n3.5\n99999999999\n 42\n");
    assert(ReadInt("> ") == 42);
    Feed(in, "-7\n");
    assert(ReadInt("> ") == -7);
    // đã hỏi lại 5 lần ở lần đọc đầu
    string o = out.str();
    size_t errs = 0;
    for (size_t p = o.find("không hợp lệ"); p != string::npos; p = o.find("không hợp lệ", p + 1)) errs++;
    assert(errs == 5);

    // ReadDouble
    Feed(in, "x\n1.5.2\nnan\ninf\n1e999\n2.5\n");
    assert(ReadDouble("> ") == 2.5);
    Feed(in, "60\n");
    assert(ReadDouble("> ") == 60.0);

    // ReadDate
    Feed(in, "32_1_2026\n1_1_2026x\n29_2_2023\n29_2_2024\n");
    assert(ReadDate("> ") == "29_2_2024");

    // ---- Chế độ hủy: "0" ném InputCancelled, và chỉ khi allowCancel ----
    Feed(in, "0\n");
    assert(ReadLine("> ") == "0");                       // mặc định "0" là giá trị bình thường
    Feed(in, "0\n");
    assert(ReadInt("> ") == 0);
    Feed(in, "0\n");
    assert(ReadDouble("> ") == 0.0);
    auto Cancels = [&](auto f) {
        try { f(); } catch (const InputCancelled&) { return true; }
        return false;
    };
    Feed(in, "0\n");
    assert(Cancels([] { ReadLine("Ho ten: ", true); }));
    Feed(in, "0\n");
    assert(Cancels([] { ReadInt("> ", true); }));
    Feed(in, "0\n");
    assert(Cancels([] { ReadDouble("> ", true); }));
    Feed(in, "0\n");
    assert(Cancels([] { ReadDate("> ", true); }));
    Feed(in, "abc\n0\n");                                // sai rồi hủy: vẫn hủy được
    assert(Cancels([] { ReadInt("> ", true); }));
    Feed(in, "00\n 0\n05\n");                            // chỉ đúng "0" mới hủy
    assert(ReadLine("> ", true) == "00");
    assert(ReadLine("> ", true) == " 0");
    assert(ReadInt("> ", true) == 5);
    out.str("");
    Feed(in, "x\n");
    ReadLine("Ho ten: ", true);
    assert(out.str() == "Ho ten (0 = quay lại): ");     // gợi ý chèn trước ": "

    // Hết dữ liệu: ReadInt phải thoát (exit 0), không lặp vô hạn
    cin.rdbuf(oldIn);
    cout.rdbuf(oldOut);
    cout << "test_input: cac ca nhap sai deu duoc hoi lai\n";
    atexit(OnExit);
    Feed(in, "abc\n");              // một dòng sai rồi hết dữ liệu
    cin.rdbuf(in.rdbuf());
    ReadInt("> ");
    cout << "test_input: LOI, ReadInt khong thoat khi het du lieu\n";
    return 1;
}
