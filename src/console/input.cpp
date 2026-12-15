#include "input.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "date_utils.h"

using namespace std;

// Thêm gợi ý "(0 = quay lại)" trước dấu ": " cuối prompt (hoặc nối vào cuối).
// Prompt đã tự nêu "0 = quay lại" thì giữ nguyên.
static string WithHint(const string& prompt) {
    const string hint = "(0 = quay lại)";
    if (prompt.find("0 = quay lại") != string::npos) return prompt;
    if (prompt.size() >= 2 && prompt.compare(prompt.size() - 2, 2, ": ") == 0)
        return prompt.substr(0, prompt.size() - 2) + " " + hint + ": ";
    return prompt + " " + hint + " ";
}

string ReadLine(const string& prompt, bool allowCancel) {
    cout << (allowCancel ? WithHint(prompt) : prompt);
    string line;
    if (!getline(cin, line)) {          // hết dữ liệu: thoát để không lặp vô hạn
        cout << "\n";
        exit(0);
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (allowCancel && line == "0") throw InputCancelled();
    return line;
}

int ReadInt(const string& prompt, bool allowCancel) {
    while (true) {
        string line = ReadLine(prompt, allowCancel);
        try {
            size_t pos = 0;
            int value = stoi(line, &pos);
            if (pos == line.size()) return value;   // phải hết chuỗi
        } catch (const invalid_argument&) {
        } catch (const out_of_range&) {
        }
        cout << "Giá trị không hợp lệ, hãy nhập một số nguyên.\n";
    }
}

double ReadDouble(const string& prompt, bool allowCancel) {
    while (true) {
        string line = ReadLine(prompt, allowCancel);
        try {
            size_t pos = 0;
            double value = stod(line, &pos);
            if (pos == line.size() && isfinite(value)) return value;
        } catch (const invalid_argument&) {
        } catch (const out_of_range&) {
        }
        cout << "Giá trị không hợp lệ, hãy nhập một số.\n";
    }
}

string ReadDate(const string& prompt, bool allowCancel) {
    while (true) {
        string line = ReadLine(prompt, allowCancel);
        if (IsValidDate(line)) return line;
        cout << "Ngày không hợp lệ, hãy nhập dạng d_m_y (ví dụ 9_12_2026).\n";
    }
}
