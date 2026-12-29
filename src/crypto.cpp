#include "crypto.h"
#include "text_formats.h"

#include <string>
#include <vector>
#include <iostream>
#include <cstdint>

using namespace std;
typedef vector<vector<uint8_t>> vv_uint8_t;

string key_size_to_string(KeySize type) {
    switch (type) {
        case AES128:
            return "AES-128";
        case AES192:
            return "AES-192";
        case AES256:
            return "AES-256";
        default:
            return "missing name";
    }
}

string cipher_mode_to_string(CipherMode mode) {
    switch (mode) {
        case ECB:
            return "ECB (Electronic Code Book)";
        case CBC:
            return "CBC (Cipher Block Chaining)";
        default:
            return "missing name";
    }
}

string padding_mode_to_string(PaddingMode mode) {
    switch (mode) {
        case PKCS7:
            return "PKCS7 padding";
        case NO_PADDING:
            return "No padding";
        default:
            return "missing name";
    }
}

int key_size_to_key_size_bits(KeySize type) {
    switch (type) {
        case AES128:
            return 128;
        case AES192:
            return 192;
        case AES256:
            return 256;
        default:
            return -1;
    }
}

int key_size_to_number_of_rounds(KeySize type) {
    switch (type) {
        case AES128:
            return 10;
        case AES192:
            return 12;
        case AES256:
            return 14;
        default:
            return -1;
    }
}

uint8_t multiply_by_02(uint8_t x) {
    uint8_t ans = (x << 1);
    if ((x & 0x80) != (uint8_t)0) {
        ans ^= 0x1B;
    }
    return ans;
}

uint8_t multiply_by_04(uint8_t x) {
    return multiply_by_02(multiply_by_02(x));
}

uint8_t multiply_by_08(uint8_t x) {
    return multiply_by_02(multiply_by_04(x));
}

uint8_t multiply_by_09(uint8_t x) {
    return multiply_by_08(x) ^ x;
}

uint8_t multiply_by_0b(uint8_t x) {
    return multiply_by_08(x) ^ multiply_by_02(x) ^ x;
}

uint8_t multiply_by_0d(uint8_t x) {
    return multiply_by_08(x) ^ multiply_by_04(x) ^ x;
}

uint8_t multiply_by_0e(uint8_t x) {
    return multiply_by_08(x) ^ multiply_by_04(x) ^ multiply_by_02(x);
}

uint32_t sub_word(uint32_t word) {
    uint32_t result = 0;
    for (int offset = 0; offset <= 24; offset += 8) {
        uint8_t sbox_val = SBOX[(uint8_t)(word >> offset)];
        result |= ((uint32_t)sbox_val << offset);
    }
    return result;
}

uint32_t rot_word(uint32_t word) {
    return (word >> 24) | (word << 8); 
}

uint32_t combine_bytes_to_word(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3) {
    return ((uint32_t)b0 << 24) | ((uint32_t)b1 << 16) | ((uint32_t)b2 << 8) | b3;
}

uint32_t rcon(int x) {
    uint8_t ans = 1;
    for (int i = 0; i < x-1; i++) {
        ans = multiply_by_02(ans);
    }
    return ((uint32_t)ans << 24);
}

void sub_bytes(vv_uint8_t &state) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < NB; col++) {
            state[row][col] = SBOX[state[row][col]];
        }
    }
}

void inv_sub_bytes(vv_uint8_t &state) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < NB; col++) {
            state[row][col] = INV_SBOX[state[row][col]];
        }
    }
}

void shift_row(vector<uint8_t> &row, int amount) {
    vector<uint8_t> tmp = row;
    int len = row.size();
    for (int i = 0; i < len; i++) {
        int dest_idx = ((i-amount)%len + len) % len;
        row[dest_idx] = tmp[i];
    }
}

void shift_rows(vv_uint8_t &state) {
    for (int i = 1; i < 4; i++) shift_row(state[i], i);
}

void inv_shift_rows(vv_uint8_t &state) {
    for (int i = 1; i < 4; i++) shift_row(state[i], -i);
}

void mix_columns(vv_uint8_t &state) {
    for (int column = 0; column < NB; column++) {
        uint8_t s0 = state[0][column], s1 = state[1][column], s2 = state[2][column], s3 = state[3][column];
        state[0][column] = multiply_by_02(s0)^multiply_by_02(s1)^s1^s2^s3;
        state[1][column] = s0^multiply_by_02(s1)^multiply_by_02(s2)^s2^s3;
        state[2][column] = s0^s1^multiply_by_02(s2)^multiply_by_02(s3)^s3;
        state[3][column] = multiply_by_02(s0)^s0^s1^s2^multiply_by_02(s3);
    }
}

void inv_mix_columns(vv_uint8_t &state) {
    for (int column = 0; column < NB; column++) {
        uint8_t s0 = state[0][column], s1 = state[1][column], s2 = state[2][column], s3 = state[3][column];
        state[0][column] = multiply_by_0e(s0)^multiply_by_0b(s1)^multiply_by_0d(s2)^multiply_by_09(s3);
        state[1][column] = multiply_by_09(s0)^multiply_by_0e(s1)^multiply_by_0b(s2)^multiply_by_0d(s3);
        state[2][column] = multiply_by_0d(s0)^multiply_by_09(s1)^multiply_by_0e(s2)^multiply_by_0b(s3);
        state[3][column] = multiply_by_0b(s0)^multiply_by_0d(s1)^multiply_by_09(s2)^multiply_by_0e(s3);
    }
}

void add_round_key(vv_uint8_t &state, const vector<uint32_t> &w) {
    if (w.size() != NB) {
        throw runtime_error("Invalid round key size");
    }
    for (int c = 0; c < NB; c++) {
        uint32_t this_w = w[c];
        for (int row = 3; row >= 0; row--) {
            state[row][c] ^= this_w;
            this_w >>= 8;
        }
    }
}

vv_uint8_t cipher_block(const vv_uint8_t &in, const vector<uint32_t> &w, KeySize key_size) {
    int nr = key_size_to_number_of_rounds(key_size);
    if (w.size() != NB*(nr+1)) {
        throw runtime_error("Invalid expanded key size");
    }
    
    vv_uint8_t state = in;
    
    add_round_key(state, vector<uint32_t>(w.begin(), w.begin()+NB));

    for (int round = 1; round < nr; round++) {
        sub_bytes(state);
        shift_rows(state);
        mix_columns(state);
        add_round_key(state, vector<uint32_t>(w.begin()+round*NB, w.begin()+(round+1)*NB));
    }

    sub_bytes(state);
    shift_rows(state);
    add_round_key(state, vector<uint32_t>(w.begin()+nr*NB, w.begin()+(nr+1)*NB));

    return state;
}

vv_uint8_t inv_cipher_block(const vv_uint8_t &in, const vector<uint32_t> &w, KeySize key_size) {
    int nr = key_size_to_number_of_rounds(key_size);
    if (w.size() != NB*(nr+1)) {
        throw runtime_error("Invalid expanded key size");
    }
    
    vv_uint8_t state = in;
    
    add_round_key(state, vector<uint32_t>(w.begin()+nr*NB, w.begin()+(nr+1)*NB));

    for (int round = nr-1; round >= 1; round--) {
        inv_shift_rows(state);
        inv_sub_bytes(state);
        add_round_key(state, vector<uint32_t>(w.begin()+round*NB, w.begin()+(round+1)*NB));
        inv_mix_columns(state);
    }

    inv_shift_rows(state);
    inv_sub_bytes(state);
    add_round_key(state, vector<uint32_t>(w.begin(), w.begin()+NB));

    return state;
}

vector<uint32_t> key_expansion(vector<uint8_t> key, KeySize key_size) {
    int nk = key_size_to_key_size_bits(key_size) / 32;
    int nr = key_size_to_number_of_rounds(key_size);

    uint32_t temp;
    int i = 0;
    vector<uint32_t> w(NB*(nr+1));
    if (key.size() != 4*nk) {
        throw runtime_error("Invalid key size");
    }

    while (i < nk) {
        w[i] = combine_bytes_to_word(key[4*i], key[4*i+1], key[4*i+2], key[4*i+3]);
        i++;
    }

    while (i < w.size()) {
        temp = w[i-1];
        if (i % nk == 0) {
            temp = sub_word(rot_word(temp))^rcon(i/nk);
        } else if (nk > 6 && i % nk == 4) {
            temp = sub_word(temp);
        }
        w[i] = w[i-nk]^temp;
        i++;
    }

    return w;
}

string word_to_hex(uint32_t b) {
    string ans(8, '0');
    for (int i = 7; i >= 0; i--) {
        if ((b&15) < 10) {
            ans[i] = '0'+(b&15);
        } else {
            ans[i] = 'a'+(b&15)-10;
        }
        b >>= 4;
    }
    return ans;
}

vector<uint8_t> hex_string_to_key(const string &key_hex, KeySize key_size) {
    int key_hex_length = key_size_to_key_size_bits(key_size) / 4;
    if (key_hex.size() != key_hex_length) {
        throw runtime_error("Key is the wrong length");
    }
    int key_byte_length = key_hex_length / 2;
    vector<uint8_t> byte_key(key_byte_length);
    for (int i = 0; i < key_byte_length; i++) {
        byte_key[i] = hex_to_byte(key_hex[2*i], key_hex[2*i+1]);
    }
    return byte_key;
}

vv_uint8_t hex_string_to_state(const string &text_hex) {
    if (text_hex.size() != 2*4*NB) {
        throw runtime_error("Invalid text size");
    }
    vv_uint8_t state(4, vector<uint8_t>(NB));
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < NB; col++) {
            int idx = col*4+row;
            state[row][col] = hex_to_byte(text_hex[2*idx], text_hex[2*idx+1]);
        }
    }
    return state;
}

string state_to_hex_string(const vv_uint8_t &state) {
    if (state.size() != 4) {
        throw runtime_error("Invalid state row count");
    }
    string text_hex(2*4*NB, ' ');
    for (int row = 0; row < 4; row++) {
        if (state[row].size() != NB) throw runtime_error("Invalid state col count");
        for (int col = 0; col < NB; col++) {
            int idx = col*4+row;
            auto txt = byte_to_hex(state[row][col]);
            text_hex[2*idx] = txt[0];
            text_hex[2*idx+1] = txt[1];
        }
    }
    return text_hex;
}

void add_pkcs7_padding(string &text_ascii) {
    int missing_bytes = 16 - (text_ascii.size() % (4*NB));
    for (int i = 0; i < missing_bytes; i++) {
        text_ascii.push_back(missing_bytes);
    }
}

void remove_pkcs7_padding(string &text_ascii) {
    if (text_ascii.empty()) {
        throw runtime_error("Cannot remove pkcs7 padding from empty string");
    }
    int padding_len = text_ascii.back();
    if (padding_len > text_ascii.size()) {
        throw runtime_error("Message contains invalid pkcs7 padding");
    }
    for (int i = 0; i < padding_len; i++) {
        if (text_ascii.back() != padding_len) {
            throw runtime_error("Message contains invalid pkcs7 padding");
        }
        text_ascii.pop_back();
    }
}

void add_padding(string &text_ascii, PaddingMode padding_mode) {
    switch (padding_mode) {
        case PKCS7:
            add_pkcs7_padding(text_ascii);
            break;
        case NO_PADDING:
        default:
            break;
    }
}

void remove_padding(string &text_ascii, PaddingMode padding_mode) {
    switch (padding_mode) {
        case PKCS7:
            remove_pkcs7_padding(text_ascii);
            break;
        case NO_PADDING:
        default:
            break;
    }
}

string aes_encrypt(string plaintext_hex, string key_hex, KeySize key_size, PaddingMode padding_mode) {
    int block_size = 2*4*NB;
    
    string plaintext_ascii = convert_text_formats(plaintext_hex, Hex, ASCII);
    add_padding(plaintext_ascii, padding_mode);
    plaintext_hex = convert_text_formats(plaintext_ascii, ASCII, Hex);

    if (plaintext_hex.size() % block_size != 0) {
        throw runtime_error("Plaintext length is not divisible into blocks");
    }

    vector<uint32_t> key = key_expansion(hex_string_to_key(key_hex, key_size), key_size);
    string ciphertext_hex;
    

    for (int block = 0; block_size*block < plaintext_hex.size(); block++) {
        vv_uint8_t state = hex_string_to_state(string(plaintext_hex.begin()+block*block_size, plaintext_hex.begin()+(block+1)*block_size));   
        vv_uint8_t encrypted_state = cipher_block(state, key, key_size);
        ciphertext_hex += state_to_hex_string(encrypted_state);
    }

    return ciphertext_hex;
}

string aes_decrypt(string ciphertext_hex, string key_hex, KeySize key_size, PaddingMode padding_mode) {
    int block_size = 2*4*NB;
    
    if (ciphertext_hex.size() % block_size != 0) {
        throw runtime_error("Ciphertext length is not divisible into blocks");
    }

    vector<uint32_t> key = key_expansion(hex_string_to_key(key_hex, key_size), key_size);
    string plaintext_hex;

    for (int block = 0; block_size*block < ciphertext_hex.size(); block++) {
        vv_uint8_t encrypted_state = hex_string_to_state(string(ciphertext_hex.begin()+block*block_size, ciphertext_hex.begin()+(block+1)*block_size));   
        vv_uint8_t state = inv_cipher_block(encrypted_state, key, key_size);
        plaintext_hex += state_to_hex_string(state);
    }

    string plaintext_ascii = convert_text_formats(plaintext_hex, Hex, ASCII);
    remove_padding(plaintext_ascii, padding_mode);
    return convert_text_formats(plaintext_ascii, ASCII, Hex);;
}

string aes_cbc_encrypt(string plaintext_hex, string key_hex, string init_vector_hex, KeySize key_size, PaddingMode padding_mode) {
    int block_size = 2*4*NB;
    
    string plaintext_ascii = convert_text_formats(plaintext_hex, Hex, ASCII);
    add_padding(plaintext_ascii, padding_mode);
    plaintext_hex = convert_text_formats(plaintext_ascii, ASCII, Hex);

    if (plaintext_hex.size() % block_size != 0) {
        throw runtime_error("Plaintext length is not divisible into blocks");
    }

    vector<uint32_t> key = key_expansion(hex_string_to_key(key_hex, key_size), key_size);
    string ciphertext_hex = init_vector_hex;

    if (init_vector_hex.size() != block_size) {
        throw runtime_error("Initialization vector is of incorrect size");
    }

    vv_uint8_t previous_state = hex_string_to_state(init_vector_hex);

    for (int block = 0; block_size*block < plaintext_hex.size(); block++) {
        vv_uint8_t state = hex_string_to_state(string(plaintext_hex.begin()+block*block_size, plaintext_hex.begin()+(block+1)*block_size));
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < NB; col++) {
                state[row][col] ^= previous_state[row][col];
            }
        }
        vv_uint8_t encrypted_state = cipher_block(state, key, key_size);
        ciphertext_hex += state_to_hex_string(encrypted_state);
        previous_state = encrypted_state;
    }

    return ciphertext_hex;
}

string aes_cbc_decrypt(string ciphertext_hex, string key_hex, KeySize key_size, PaddingMode padding_mode) {
    int block_size = 2*4*NB;

    if (ciphertext_hex.size() < block_size) {
        throw runtime_error("Ciphertext is too short, can't extract initialization vector");
    }

    // extract IV
    string init_vector_hex = string(ciphertext_hex.begin(), ciphertext_hex.begin()+block_size);
    ciphertext_hex = string(ciphertext_hex.begin()+block_size, ciphertext_hex.end());

    if (ciphertext_hex.size() % block_size != 0) {
        throw runtime_error("Ciphertext length is not divisible into blocks");
    }

    vector<uint32_t> key = key_expansion(hex_string_to_key(key_hex, key_size), key_size);
    string plaintext_hex;

    vv_uint8_t previous_state = hex_string_to_state(init_vector_hex);
    
    for (int block = 0; block_size*block < ciphertext_hex.size(); block++) {
        vv_uint8_t encrypted_state = hex_string_to_state(string(ciphertext_hex.begin()+block*block_size, ciphertext_hex.begin()+(block+1)*block_size));   
        vv_uint8_t state = inv_cipher_block(encrypted_state, key, key_size);
        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < NB; col++) {
                state[row][col] ^= previous_state[row][col];
            }
        }
        plaintext_hex += state_to_hex_string(state);
        previous_state = encrypted_state;
    }

    string plaintext_ascii = convert_text_formats(plaintext_hex, Hex, ASCII);
    remove_padding(plaintext_ascii, padding_mode);
    return convert_text_formats(plaintext_ascii, ASCII, Hex);
}

// int main() {

//     string plaintxt = "00112233445566778899aabbccddeeff";
//     string key = "000102030405060708090a0b0c0d0e0f";
//     // key = "2b7e151628aed2a6abf7158809cf4f3c";

//     vv_uint8_t xample(4, vector<uint8_t>(NB));
//     for (int i = 0; i < 4; i++) {
//         for (int j = 0; j < 4; j++) {
//             int idx = j*4+i;
//             xample[i][j] = hex_to_byte(plaintxt[2*idx], plaintxt[2*idx+1]);
//         }
//     }
//     vector<uint8_t> keyz(16);
//     for (int i = 0; i < 16; i++) {
//         keyz[i] = hex_to_byte(key[2*i], key[2*i+1]);
//     }

//     auto ws = key_expansion(keyz, AES128);
//     for (auto &i : ws) {
//         cout << word_to_hex(i) << " ";
//     }
//     cout << "\n";
//     vv_uint8_t outpz = cipher_block(xample, ws, AES128);

//     for (int i = 0; i < 4; i++) {
//         for (int j = 0; j < 4; j++) {
//             cout << byte_to_hex(outpz[i][j]) << " ";
//         }
//         cout << "\n";
//     }

//     auto outpz2 = inv_cipher_block(outpz, ws, AES128);
//     for (int i = 0; i < 4; i++) {
//         for (int j = 0; j < 4; j++) {
//             cout << byte_to_hex(outpz2[i][j]) << " ";
//         }
//         cout << "\n";
//     }

//     // vv_uint8_t test(4, vector<uint8_t>(NB));
//     // for (int i = 0; i < 4; i++) {
//     //     for (int j = 0; j < 4; j++) {
//     //         test[i][j] = i*4+j;
//     //     }
//     // }
//     // shift_rows(test);
//     // for (int i = 0; i < 4; i++) {
//     //     for (int j = 0; j < 4; j++) {
//     //         cout << (int)test[i][j] << " ";
//     //     }
//     //     cout << "\n";
//     // }
//     // vector<uint> w(44, 1);
//     // for (int i = 0; i < 44; i++) w[i] = i;
//     // vv_uint8_t outp = cipher_block(test, w, AES128);

//     // for (int i = 0; i < 4; i++) {
//     //     for (int j = 0; j < 4; j++) {
//     //         cout << (int)outp[i][j] << " ";
//     //     }
//     //     cout << "\n";
//     // }
//     return 0;
// }