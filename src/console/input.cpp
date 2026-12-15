#include "input.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "date_utils.h"

using namespace std;

string ReadLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {          // hết dữ liệu: thoát để không lặp vô hạn
        cout << "\n";
        exit(0);
    }
    return line;
}

int ReadInt(const string& prompt) {
    while (true) {
        string line = ReadLine(prompt);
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

double ReadDouble(const string& prompt) {
    while (true) {
        string line = ReadLine(prompt);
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

string ReadDate(const string& prompt) {
    while (true) {
        string line = ReadLine(prompt);
        if (IsValidDate(line)) return line;
        cout << "Ngày không hợp lệ, hãy nhập dạng d_m_y (ví dụ 9_12_2026).\n";
    }
}
