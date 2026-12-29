#pragma once

#include <string>
#include <array>
#include <cstdint>

enum TextFormat {
    Hex,
    ASCII
};

constexpr std::array ALL_TEXT_FORMATS {
    Hex,
    ASCII
};

std::string text_format_to_string(TextFormat format);

uint8_t hex_to_byte(char a, char b);
std::string byte_to_hex(uint8_t b);

std::string convert_text_formats(const std::string &text, TextFormat from, TextFormat to);