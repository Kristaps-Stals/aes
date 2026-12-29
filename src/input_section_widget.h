#pragma once

#include "text_formats.h"

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QComboBox>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>

#include <string>
#include <optional>

class InputSectionWidget : public QWidget {
public:
    enum InputType {
        Text,
        File,
        None
    };

private:
    QLabel *title_text;
    QHBoxLayout *header_h_layout;
    QVBoxLayout *main_v_layout;
    QComboBox *text_format_dropdown, *input_type_dropdown;
    QTextEdit *text_input_field;
    QLineEdit *file_input_field;
    QPushButton *select_file_button;

    InputType current_type = InputType::None;
    TextFormat current_text_format = TextFormat::Hex;

    void set_text_input_visibility(bool value);
    void set_file_input_visibility(bool value);
    void set_input_type(int type_int);
    void select_file();
    QString do_file_selection_dialog();
    bool write_input_file_text(const std::string &text);
    std::optional<std::string> get_file_input_text();

    void on_text_format_changed(int format_int);

public:
    InputSectionWidget(QWidget *parent = nullptr);
    void set_title_text(const std::string &text);
    InputType get_current_input_type();
    std::optional<std::string> get_input_text();
    std::optional<std::string> get_input_text_in_format(TextFormat format);
    bool write_input_text(const std::string &text);
    bool write_input_text_in_format(const std::string &text, TextFormat format);
    TextFormat get_current_text_format();
    void set_allowed_text_formats(const std::vector<TextFormat> &allowed);
};
