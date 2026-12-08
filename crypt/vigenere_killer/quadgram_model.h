#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>

// алфавит из 32 букв без Ё
extern const std::string ALPHABET;
constexpr size_t ALPHABET_SIZE = 32;

// штраф для квадграммы которой нет в файле
constexpr float FLOOR_SCORE = -2.0f;
struct Quadgram {
    uint32_t code; 
    float score;
};

std::vector<uint8_t> read_letters(const std::string&);
std::string letters_to_text(const std::vector<uint8_t>&);
std::vector<Quadgram> load_quadgrams(const std::string&);
double quadgram_score(const std::vector<uint8_t>&, const std::vector<Quadgram>&); 