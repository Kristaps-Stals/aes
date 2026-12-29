#include "text_formats.h"
#include <string>
#include <iostream>
#include <cstdint>

std::string text_format_to_string(TextFormat format) {
    switch (format) {
        case ASCII:
            return "ASCII";
        case Hex:
            return "Hex";
        default:
            return "missing name";
    }
}

char to_lowercase(char a) {
    if (a >= 'A' && a <= 'Z') return a^32;
    return a;
}

uint8_t hex_to_byte(char a, char b) {
    a = to_lowercase(a);
    b = to_lowercase(b);
    uint8_t ans = 0;
    if (a >= '0' && a <= '9') {
        ans += 16*(a-'0');
    } else if (a >= 'a' && a <= 'f') {
        ans += 16*(10+a-'a');
    }
    if (b >= '0' && b <= '9') {
        ans += b-'0';
    } else if (b >= 'a' && a <= 'f') {
        ans += 10+b-'a';
    }
    return ans;
}

std::string byte_to_hex(uint8_t b) {
    std::string ans(2, '0');
    if ((b&15) < 10) {
        ans[1] = '0'+(b&15);
    } else {
        ans[1] = 'a'+(b&15)-10;
    }
    b >>= 4;
    if ((b&15) < 10) {
        ans[0] = '0'+(b&15);
    } else {
        ans[0] = 'a'+(b&15)-10;
    }
    return ans;
}

std::string hex_string_to_ascii_string(const std::string &text_hex) {
    std::string text_ascii;
    for (int i = 0; i < text_hex.size(); i += 2) {
        if (i+1 >= text_hex.size()) {
            text_ascii.push_back(hex_to_byte(text_hex[i], '0'));
            break;   
        }
        text_ascii.push_back(hex_to_byte(text_hex[i], text_hex[i+1]));
    }
    return text_ascii;
}

std::string ascii_string_to_hex_string(const std::string &text_ascii) {
    std::string text_hex;
    for (int i = 0; i < text_ascii.size(); i++) {
        text_hex += byte_to_hex(text_ascii[i]);
    }
    return text_hex;
}

std::string convert_text_formats(const std::string &text, TextFormat from, TextFormat to) {
    if (from == to) return text;

    // convert to ascii
    std::string text_ascii;
    switch (from) {
        case Hex:
            text_ascii = hex_string_to_ascii_string(text);
            break;
        case ASCII:
            text_ascii = text;
            break;
        default:
            throw std::runtime_error("Format not implemented");
    }

    // convert to target
    std::string result;
    switch (to) {
        case Hex:
            result = ascii_string_to_hex_string(text_ascii);
            break;
        case ASCII:
            result = text_ascii;
            break;
        default:
            throw std::runtime_error("Format not implemented");
    }
    return result;
}