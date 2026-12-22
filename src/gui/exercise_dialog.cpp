#include "exercise_dialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <cmath>

#include "customers.h"
#include "exercises.h"
#include "text_utils.h"

ExerciseDialog::ExerciseDialog(QWidget* parent) : QDialog(parent), editMode(false) {
    Build("Thêm bài tập");
    nameEdit->setFocus();
}

ExerciseDialog::ExerciseDialog(const Exercise& e, QWidget* parent) : QDialog(parent), editMode(true) {
    Build("Sửa bài tập");
    nameEdit->setText(QString::fromStdString(e.name));
    nameEdit->setEnabled(false);
    // 15 chữ số, bằng độ chính xác của SaveExercises: bấm Lưu mà không sửa thì giá trị không đổi.
    metEdit->setText(QString::number(e.MET, 'g', 15));
    hoursEdit->setText(QString::number(e.hours, 'g', 15));
    metEdit->setFocus();
}

void ExerciseDialog::Build(const QString& title) {
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(460);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    auto* heading = new QLabel(title, this);
    heading->setObjectName("dialogTitle");
    layout->addWidget(heading);

    auto* form = new QFormLayout();
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(10);
    nameEdit = new QLineEdit(this);
    nameEdit->setObjectName("exerciseNameEdit");
    nameEdit->setPlaceholderText("Ví dụ: Chạy bộ");
    metEdit = new QLineEdit(this);
    metEdit->setObjectName("metEdit");
    metEdit->setPlaceholderText(QString("Lớn hơn 0, tối đa %1").arg(MAX_MET));
    hoursEdit = new QLineEdit(this);
    hoursEdit->setObjectName("hoursEdit");
    hoursEdit->setPlaceholderText(QString("Lớn hơn 0, tối đa %1 (ví dụ 0.5 = 30 phút)").arg(MAX_SESSION_HOURS));
    form->addRow("Tên bài tập", nameEdit);
    form->addRow("MET", metEdit);
    form->addRow("Thời lượng (giờ)", hoursEdit);
    layout->addLayout(form);

    errorLabel = new QLabel(this);
    errorLabel->setObjectName("errorLabel");
    errorLabel->setWordWrap(true);
    errorLabel->setVisible(false);
    layout->addWidget(errorLabel);

    auto* buttons = new QDialogButtonBox(this);
    auto* ok = buttons->addButton(editMode ? "Lưu" : "Thêm", QDialogButtonBox::AcceptRole);
    ok->setObjectName("okButton");
    ok->setProperty("variant", "primary");
    auto* cancel = buttons->addButton("Hủy", QDialogButtonBox::RejectRole);
    cancel->setObjectName("secondaryButton");
    cancel->setProperty("variant", "danger");
    ok->setDefault(true);
    for (QPushButton* b : {ok, cancel}) {
        b->setCursor(Qt::PointingHandCursor);
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &ExerciseDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    for (QLineEdit* e : {nameEdit, metEdit, hoursEdit})
        connect(e, &QLineEdit::textEdited, errorLabel, &QLabel::hide);
}

QString ExerciseDialog::Name() const { return nameEdit->text().trimmed(); }

double ExerciseDialog::MET() const {
    double v = 0;
    ParseDecimal(metEdit->text(), v);
    return v;
}

double ExerciseDialog::Hours() const {
    double v = 0;
    ParseDecimal(hoursEdit->text(), v);
    return v;
}

QString ExerciseDialog::Validate() const {
    if (!editMode) {
        std::string name = Name().toStdString();
        if (name.empty()) return "Nhập tên bài tập.";
        if (HasForbiddenChar(name))
            return "Tên bài tập không được chứa dấu | hoặc xuống dòng, và không được đúng bằng 0.";
        if (FindExercise(name) != -1) return "Đã có bài tập tên này.";
    }
    double met = 0, hours = 0;
    if (!ParseDecimal(metEdit->text(), met)) return "MET phải là một số.";
    if (met <= 0 || met > MAX_MET) return QString("MET phải lớn hơn 0 và không quá %1.").arg(MAX_MET);
    if (!ParseDecimal(hoursEdit->text(), hours)) return "Thời lượng phải là một số (tính bằng giờ).";
    if (hours <= 0 || hours > MAX_SESSION_HOURS)
        return QString("Thời lượng phải lớn hơn 0 và không quá %1 giờ.").arg(MAX_SESSION_HOURS);
    if (std::lround(hours * 60) < 1) return "Thời lượng quá ngắn: phải làm tròn được ít nhất 1 phút.";
    return "";
}

void ExerciseDialog::accept() {
    QString error = Validate();
    if (!error.isEmpty()) {
        errorLabel->setText(error);
        errorLabel->show();
        return;
    }
    QDialog::accept();
}
