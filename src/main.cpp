#include "crypto.h"
#include "input_section_widget.h"
#include "text_formats.h"

#include <QApplication>
#include <QPushButton>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QFileDialog>
#include <QFile>
#include <QDebug>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QByteArray>

#include <string>
#include <optional>

class MainSectionWidget : public QWidget {
private:
    QVBoxLayout *main_v_layout;
    QHBoxLayout *encryption_type_h_layout, *input_sections_h_layout, *crypto_button_h_layout, *key_section_h_layout, *generate_button_h_layout;
    InputSectionWidget *plaintext_section, *ciphertext_section, *key_section, *initialization_vector_section;
    QPushButton *encrypt_button, *decrypt_button, *generate_random_key_button, *generate_random_initialization_vector_button;
    QComboBox *key_size_dropdown, *cipher_mode_dropdown, *padding_mode_dropdown;
    QLabel *key_size_label, *cipher_mode_label, *padding_mode_label;

    KeySize get_current_key_size() {
        return (KeySize)key_size_dropdown->currentData().toInt();
    }

    CipherMode get_current_cipher_mode() {
        return (CipherMode)cipher_mode_dropdown->currentData().toInt();
    }

    PaddingMode get_current_padding_mode() {
        return (PaddingMode)padding_mode_dropdown->currentData().toInt();
    }

    void encrypt() {
        auto plaintext_opt = plaintext_section->get_input_text_in_format(Hex);
        if (!plaintext_opt.has_value()) return;
        std::string plaintext = plaintext_opt.value();
        
        auto key_opt = key_section->get_input_text_in_format(Hex);
        if (!key_opt.has_value()) return;
        std::string key = key_opt.value();

        std::string ciphertext;
        try {
            switch (get_current_cipher_mode()) {
                case ECB:
                    ciphertext = aes_encrypt(plaintext, key, get_current_key_size(), get_current_padding_mode());
                    break;
                case CBC: {
                    auto iv_opt = initialization_vector_section->get_input_text_in_format(Hex);
                    if (!iv_opt.has_value()) return;
                    std::string iv = iv_opt.value();
                    ciphertext = aes_cbc_encrypt(plaintext, key, iv, get_current_key_size(), get_current_padding_mode());
                    break;
                }
                default:
                    throw std::runtime_error("Cipher mode not implemented");
            }
        } catch (const std::runtime_error &e){
            std::string error_msg = e.what();
            QMessageBox::critical(window(), "Error", QString::fromStdString("Failed to encrypt: " + error_msg));
            return;
        }

        if (!ciphertext_section->write_input_text_in_format(ciphertext, Hex)) return;
        QMessageBox::information(window(), "Success", "Data successfully encrypted!");
    }

    void decrypt() {
        auto ciphertext_opt = ciphertext_section->get_input_text_in_format(Hex);
        if (!ciphertext_opt.has_value()) return;
        std::string ciphertext = ciphertext_opt.value();

        auto key_opt = key_section->get_input_text_in_format(Hex);
        if (!key_opt.has_value()) return;
        std::string key = key_opt.value();
        std::string plaintext;

        try {
            switch (get_current_cipher_mode()) {
                case ECB:
                    plaintext = aes_decrypt(ciphertext, key, get_current_key_size(), get_current_padding_mode());
                    break;
                case CBC:
                    plaintext = aes_cbc_decrypt(ciphertext, key, get_current_key_size(), get_current_padding_mode());
                    break;
                default:
                    throw std::runtime_error("Cipher mode not implemeneted");
            }
            
        } catch (const std::runtime_error &e){
            std::string error_msg = e.what();
            QMessageBox::critical(window(), "Error", QString::fromStdString("Failed to decrypt: " + error_msg));
            return;
        }

        if (!plaintext_section->write_input_text_in_format(plaintext, TextFormat::Hex)) return;
        QMessageBox::information(window(), "Success", "Data successfully decrypted!");
    }

    void generate_new_key() {
        int key_byte_count = key_size_to_key_size_bits(get_current_key_size())/8;
        QByteArray key(key_byte_count, Qt::Uninitialized);

        QRandomGenerator::system()->fillRange(
            reinterpret_cast<quint32*>(key.data()),
            key.size() / sizeof(quint32)
        );
        
        if (!key_section->write_input_text_in_format(key.toHex().toStdString(), TextFormat::Hex)) {
            return;
        }
        QMessageBox::information(window(), "Success", "Key successfully generated!");
    }

    void generate_new_initialization_vector() {
        int byte_count = 16;
        QByteArray vector(byte_count, Qt::Uninitialized);

        QRandomGenerator::system()->fillRange(
            reinterpret_cast<quint32*>(vector.data()),
            vector.size() / sizeof(quint32)
        );
        
        if (!initialization_vector_section->write_input_text_in_format(vector.toHex().toStdString(), TextFormat::Hex)) {
            return;
        }
        QMessageBox::information(window(), "Success", "Initialization vector successfully generated!");
    }

    void set_initialization_vector_visibility(bool value) {
        initialization_vector_section->setVisible(value);
        generate_random_initialization_vector_button->setVisible(value);
    }

    void on_cipher_mode_changed(int type_int) {
        CipherMode type = (CipherMode)type_int;
        if (type == CBC) {
            set_initialization_vector_visibility(true);
        } else {
            set_initialization_vector_visibility(false);
        }
    }

public: 
    MainSectionWidget(QWidget *parent = nullptr) : QWidget(parent) {
        main_v_layout = new QVBoxLayout(this);

        encryption_type_h_layout = new QHBoxLayout;
        main_v_layout->addLayout(encryption_type_h_layout);

        key_size_label = new QLabel("Key size:");
        encryption_type_h_layout->addWidget(key_size_label);

        key_size_dropdown = new QComboBox;
        for (auto key_size : ALL_KEY_SIZES) {
            key_size_dropdown->addItem(
                QString::fromStdString(key_size_to_string(key_size)),
                key_size
            );
        }
        key_size_dropdown->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Preferred
        );
        encryption_type_h_layout->addWidget(key_size_dropdown);

        cipher_mode_label = new QLabel("Cipher mode:");
        encryption_type_h_layout->addWidget(cipher_mode_label);

        cipher_mode_dropdown = new QComboBox;
        for (auto cipher_mode : ALL_CIPHER_MODES) {
            cipher_mode_dropdown->addItem(
                QString::fromStdString(cipher_mode_to_string(cipher_mode)),
                cipher_mode
            );
        }
        connect(
            cipher_mode_dropdown,
            &QComboBox::currentIndexChanged,
            this,
            &MainSectionWidget::on_cipher_mode_changed
        );
        cipher_mode_dropdown->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Preferred
        );
        encryption_type_h_layout->addWidget(cipher_mode_dropdown);

        padding_mode_label = new QLabel("Padding:");
        encryption_type_h_layout->addWidget(padding_mode_label);

        padding_mode_dropdown = new QComboBox;
        for (auto padding_mode : ALL_PADDING_MODES) {
            padding_mode_dropdown->addItem(
                QString::fromStdString(padding_mode_to_string(padding_mode)),
                padding_mode
            );
        }
        padding_mode_dropdown->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Preferred
        );
        encryption_type_h_layout->addWidget(padding_mode_dropdown);

        QFrame *line1 = new QFrame;
        line1->setFrameShape(QFrame::HLine);
        line1->setFrameShadow(QFrame::Sunken);
        main_v_layout->addWidget(line1);

        input_sections_h_layout = new QHBoxLayout;
        main_v_layout->addLayout(input_sections_h_layout);

        plaintext_section = new InputSectionWidget();
        plaintext_section->set_title_text("Plaintext");
        input_sections_h_layout->addWidget(plaintext_section);

        ciphertext_section = new InputSectionWidget();
        ciphertext_section->set_title_text("Ciphertext");
        ciphertext_section->set_allowed_text_formats({Hex});
        input_sections_h_layout->addWidget(ciphertext_section);

        crypto_button_h_layout = new QHBoxLayout;
        main_v_layout->addLayout(crypto_button_h_layout);

        encrypt_button = new QPushButton("Encrypt");
        connect(
            encrypt_button,
            &QPushButton::clicked,
            this,
            &MainSectionWidget::encrypt
        );
        crypto_button_h_layout->addWidget(encrypt_button);

        decrypt_button = new QPushButton("Decrypt");
        connect(
            decrypt_button,
            &QPushButton::clicked,
            this,
            &MainSectionWidget::decrypt
        );
        crypto_button_h_layout->addWidget(decrypt_button);

        main_v_layout->addStretch();

        QFrame *line2 = new QFrame;
        line2->setFrameShape(QFrame::HLine);
        line2->setFrameShadow(QFrame::Sunken);
        main_v_layout->addWidget(line2);

        key_section_h_layout = new QHBoxLayout;
        main_v_layout->addLayout(key_section_h_layout);

        key_section = new InputSectionWidget;
        key_section->set_title_text("Key");
        key_section->set_allowed_text_formats({Hex});
        key_section_h_layout->addWidget(key_section);

        initialization_vector_section = new InputSectionWidget;
        initialization_vector_section->set_title_text("Initialization Vector");
        initialization_vector_section->set_allowed_text_formats({Hex});
        key_section_h_layout->addWidget(initialization_vector_section);

        generate_button_h_layout = new QHBoxLayout;
        main_v_layout->addLayout(generate_button_h_layout);

        generate_random_key_button = new QPushButton("Generate random key");
        connect(
            generate_random_key_button,
            &QPushButton::clicked,
            this,
            &MainSectionWidget::generate_new_key
        );
        generate_button_h_layout->addWidget(generate_random_key_button);

        generate_random_initialization_vector_button = new QPushButton("Generate random initialization vector");
        connect(
            generate_random_initialization_vector_button,
            &QPushButton::clicked,
            this,
            &MainSectionWidget::generate_new_initialization_vector
        );
        generate_button_h_layout->addWidget(generate_random_initialization_vector_button);

        on_cipher_mode_changed(cipher_mode_dropdown->currentData().toInt());
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainSectionWidget window;
    window.setWindowTitle("AES app");
    window.resize(1000, 800);
    window.show();

    return app.exec();
}
