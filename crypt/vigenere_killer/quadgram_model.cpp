#include "quadgram_model.h"
#include <fstream>
#include <iterator>
#include <algorithm>
#include <cmath>

const std::string ALPHABET = "АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ";

static int letter_index(uint8_t first, uint8_t second) {
    if(first == 0xD0 && second >= 0x90 && second <= 0xAF) {
        return second - 0x90;
    }
    return -1;
}

static uint32_t quadgram_code(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
    return ((uint32_t)a << 18) | ((uint32_t)b << 12) | ((uint32_t)c << 6) | (uint32_t)d;
}

static bool compare_quadgrams(const Quadgram& a, const Quadgram& b) {
    return a.code < b.code;
}

static bool compare_code(const Quadgram& item, uint32_t code) {
    return item.code < code;
}

static std::string read_file(const std::string& path) {
    std::ifstream fin(path, std::ios::binary);
    if(!fin) {
        throw "не удалось открыть файл " + path;
    }
    return std::string(std::istreambuf_iterator<char>(fin), std::istreambuf_iterator<char>());
}

std::vector<uint8_t> read_letters(const std::string& path) {
    std::string data = read_file(path);
    while(!data.empty() && (data.back() == '\n' || data.back() == '\r')) {
        data.pop_back();
    }
    if(data.size() % 2 != 0) {
        throw "файл " + path + " не похож на utf-8 текст из русских букв";
    }
    std::vector<uint8_t> letters;
    letters.reserve(data.size() / 2);
    for(size_t i{0}; i < data.size(); i += 2) {
        int index = letter_index((uint8_t)data[i], (uint8_t)data[i + 1]);
        if(index < 0) {
            throw "в " + path + " не буква алфавита на позиции " + std::to_string(i / 2);
        }
        letters.push_back((uint8_t)index);
    }
    return letters;
}

std::string letters_to_text(const std::vector<uint8_t>& letters) {
    std::string text;
    text.reserve(letters.size() * 2);
    for(uint8_t letter : letters) {
        text += ALPHABET.substr(2 * letter, 2);
    }
    return text;
}

std::vector<Quadgram> load_quadgrams(const std::string& path) {
    std::ifstream fin(path);
    if(!fin) {
        throw "не удалось открыть файл " + path;
    }
    std::vector<Quadgram> quadgrams;
    std::string word;
    uint32_t count{0};
    while(fin >> word >> count) {
        uint8_t letters[4]{};
        for(size_t i{0}; i < 4; ++i) {
            uint8_t second = (uint8_t)word[2 * i + 1];
            letters[i] = (uint8_t)(second == 0x81 ? 32 : second - 0x90);
        }
        quadgrams.push_back(Quadgram{quadgram_code(letters[0], letters[1], letters[2], letters[3]), (float)std::log10((double)count)});
    }
    std::sort(quadgrams.begin(), quadgrams.end(), compare_quadgrams);
    return quadgrams;
}

double quadgram_score(const std::vector<uint8_t>& letters, const std::vector<Quadgram>& quadgrams) {
    if(letters.size() < 4) {
        return 0.0;
    }
    double sum{0.0};
    for(size_t i{3}; i < letters.size(); ++i) {
        uint32_t code = quadgram_code(letters[i - 3], letters[i - 2], letters[i - 1], letters[i]);
        auto it = std::lower_bound(quadgrams.begin(), quadgrams.end(), code, compare_code);
        sum += (it != quadgrams.end() && it->code == code) ? it->score : FLOOR_SCORE;
    }
    return sum;
}