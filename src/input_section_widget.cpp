#include "input_section_widget.h"
#include "text_formats.h"

#include <QFileDialog>
#include <QFile>
#include <QIODevice>
#include <QMessageBox>

InputSectionWidget::InputSectionWidget(QWidget *parent) : QWidget(parent) {
    main_v_layout = new QVBoxLayout(this);

    header_h_layout = new QHBoxLayout;
    main_v_layout->addLayout(header_h_layout);
    
    title_text = new QLabel("Title text");
    header_h_layout->addWidget(title_text);

    text_format_dropdown = new QComboBox;
    for (auto text_format : ALL_TEXT_FORMATS) {
        text_format_dropdown->addItem(
            QString::fromStdString(text_format_to_string(text_format)),
            text_format
        );
    }
    connect(
        text_format_dropdown,
        &QComboBox::currentIndexChanged,
        this,
        &InputSectionWidget::on_text_format_changed
    );
    header_h_layout->addWidget(text_format_dropdown);

    input_type_dropdown = new QComboBox;
    input_type_dropdown->addItem("Text", InputType::Text);
    input_type_dropdown->addItem("File", InputType::File);
    connect(
        input_type_dropdown,
        &QComboBox::currentIndexChanged,
        this,
        &InputSectionWidget::set_input_type
    );
    header_h_layout->addWidget(input_type_dropdown);

    text_input_field = new QTextEdit;
    main_v_layout->addWidget(text_input_field);

    file_input_field = new QLineEdit;
    main_v_layout->addWidget(file_input_field);

    select_file_button = new QPushButton("Select file");
    connect(
        select_file_button,
        &QPushButton::clicked,
        this, 
        &InputSectionWidget::select_file
    );
    main_v_layout->addWidget(select_file_button);

    main_v_layout->addStretch();

    set_text_input_visibility(false);
    set_file_input_visibility(false);
    set_input_type(input_type_dropdown->currentData().toInt());
}

void InputSectionWidget::set_text_input_visibility(bool value) {
    text_input_field->setVisible(value);
}

void InputSectionWidget::set_file_input_visibility(bool value) {
    file_input_field->setVisible(value);
    select_file_button->setVisible(value);
}

void InputSectionWidget::set_input_type(int type_int) {
    // turn off previous type
    switch (current_type) {
        case InputSectionWidget::InputType::Text:
            set_text_input_visibility(false);
            break;
        case InputSectionWidget::InputType::File:
            set_file_input_visibility(false);
            break;
    }

    current_type = (InputType)type_int;

    // turn on new type
    switch(current_type) {
        case InputSectionWidget::InputType::Text:
            set_text_input_visibility(true);
            break;
        case InputSectionWidget::InputType::File:
            set_file_input_visibility(true);
            break;
    }
}

QString InputSectionWidget::do_file_selection_dialog() {
    QFileDialog dialog(this, "Select file");

    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setAcceptMode(QFileDialog::AcceptOpen);

    if (dialog.exec() == QDialog::Accepted) {
        return dialog.selectedFiles().first();
    }

    return {};
}

void InputSectionWidget::select_file() {
    QString file_path = do_file_selection_dialog();
    if (file_path.isEmpty()) return;
    file_input_field->setText(file_path);
}

std::optional<std::string> InputSectionWidget::get_file_input_text() {
    QString file_path = file_input_field->text();
    QFile file(file_path);

    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(window(), "Error", "Failed to read from file: \"" + file_path + "\"\n" + file.errorString());
        return std::nullopt;
    }

    QByteArray content = file.readAll();
    file.close();
    return std::string(content.constData(), content.size());
}

std::optional<std::string> InputSectionWidget::get_input_text() {
    switch (current_type) {
        case InputSectionWidget::InputType::Text:
            return text_input_field->toPlainText().toLatin1().toStdString();
        case InputSectionWidget::InputType::File:
            return get_file_input_text();
        default:
            return std::nullopt;
    }
}

std::optional<std::string> InputSectionWidget::get_input_text_in_format(TextFormat format) {
    auto str = get_input_text();
    if (!str.has_value()) return str;
    return convert_text_formats(str.value(), current_text_format, format);
}

bool InputSectionWidget::write_input_file_text(const std::string &text) {
    QString file_path = file_input_field->text();
    QFile file(file_path);

    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(window(), "Error", "Failed to write to file: \"" + file_path + "\"\n" + file.errorString());
        return false;
    }
    if (!file.write(QByteArray::fromStdString(text))) {
        QMessageBox::critical(window(), "Error", "Failed to write to file: \"" + file_path + "\"\n" + file.errorString());
        return false;
    }
    file.close();
    return true;
}

bool InputSectionWidget::write_input_text(const std::string &text) {
    switch (current_type) {
        case InputSectionWidget::InputType::Text:
            text_input_field->setPlainText(QString::fromLatin1(text));
            return true;
        case InputSectionWidget::InputType::File:
            return write_input_file_text(text);
        default:
            return false;
    }
}

bool InputSectionWidget::write_input_text_in_format(const std::string &text, TextFormat format) {
    return write_input_text(convert_text_formats(text, format, current_text_format));
}

void InputSectionWidget::set_title_text(const std::string &text) {
    title_text->setText(QString::fromStdString(text));
}

InputSectionWidget::InputType InputSectionWidget::get_current_input_type() {
    return current_type;
}

TextFormat InputSectionWidget::get_current_text_format() {
    return (TextFormat)text_format_dropdown->currentData().toInt();
}

void InputSectionWidget::on_text_format_changed(int format_int) {
    if (format_int == -1) return;
    TextFormat new_format = (TextFormat)format_int;
    std::string current_text = text_input_field->toPlainText().toLatin1().toStdString();
    text_input_field->setPlainText(QString::fromLatin1(convert_text_formats(current_text, current_text_format, new_format)));
    current_text_format = new_format;
}

void InputSectionWidget::set_allowed_text_formats(const std::vector<TextFormat> &allowed) {
    text_format_dropdown->clear();
    for (auto text_format : allowed) {
        text_format_dropdown->addItem(
            QString::fromStdString(text_format_to_string(text_format)),
            text_format
        );
    }
    on_text_format_changed(text_format_dropdown->currentData().toInt());
}