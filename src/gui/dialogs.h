#pragma once
#include <QString>

class QWidget;

// Hộp thoại xác nhận dùng chung cho các thao tác không hoàn tác được (xóa khách, từ chối...).
// Hai nút: nút xác nhận (objectName "dangerButton" khi danger = true, ngược lại "okButton")
// và nút "Hủy" (objectName "secondaryButton"). Nút mặc định (Enter) là Hủy để tránh bấm nhầm.
// Trả true khi người dùng chọn nút xác nhận.
bool AskConfirm(QWidget* parent, const QString& title, const QString& text,
                const QString& confirmText, bool danger);
