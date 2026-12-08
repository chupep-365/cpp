#include "vigenere_solver.h"
#include <algorithm>
#include <utility>
#include <iostream>

static const double RUSSIAN_IC = 0.0553;
static const double RANDOM_IC = 0.03125;

struct KeyNode {
    std::vector<uint8_t> key;
    double score;
};

static uint8_t shift_letter(uint8_t letter, uint8_t shift) {
    uint8_t value = (uint8_t)(letter + shift);
    if(value >= ALPHABET_SIZE) {
        value = (uint8_t)(value - ALPHABET_SIZE);
    }
    return value;
}

static void decrypt_into(const std::vector<uint8_t>& cipher, const std::vector<uint8_t>& key, std::vector<uint8_t>& plain) {
    size_t length = key.size();
    plain.resize(cipher.size());
    for(size_t j{0}; j < length; ++j) {
        uint8_t back = (uint8_t)(ALPHABET_SIZE - key[j]);
        for(size_t i = j; i < cipher.size(); i += length) {
            plain[i] = shift_letter(cipher[i], back);
        }
    }
}

static double index_of_coincidence(const std::vector<uint8_t>& letters) {
    size_t n = letters.size();
    if(n < 2) {
        return 0.0;
    }
    uint64_t counts[ALPHABET_SIZE]{};
    for(uint8_t letter : letters) {
        ++counts[letter];
    }
    uint64_t pairs{0};
    for(size_t j{0}; j < ALPHABET_SIZE; ++j) {
        if(counts[j] > 1) {
            pairs += counts[j] * (counts[j] - 1);
        }
    }
    return (double)pairs / ((double)n * (double)(n - 1));
}

std::vector<uint8_t> decrypt(const std::vector<uint8_t>& cipher, const std::vector<uint8_t>& key) {
    std::vector<uint8_t> plain;
    decrypt_into(cipher, key, plain);
    return plain;
}

static std::vector<uint8_t> hill_climb(const std::vector<uint8_t>& part, std::vector<uint8_t> key, const std::vector<Quadgram>& quadgrams, size_t passes) {
    size_t length = key.size();
    std::vector<uint8_t> plain = decrypt(part, key);
    for(size_t pass{0}; pass < passes; ++pass) {
        bool changed{false};
        for(size_t j{0}; j < length; ++j) {
            uint8_t current = key[j];
            uint8_t best_shift = current;
            double best_score = quadgram_score(plain, quadgrams);
            for(size_t shift{0}; shift < ALPHABET_SIZE; ++shift) {
                if(shift == current) {
                    continue;
                }
                uint8_t back = (uint8_t)(ALPHABET_SIZE - shift);
                for(size_t i = j; i < part.size(); i += length) {
                    plain[i] = shift_letter(part[i], back);
                }
                double score = quadgram_score(plain, quadgrams);
                if(score > best_score) {
                    best_score = score; best_shift = (uint8_t)shift;
                }
            }
            uint8_t back = (uint8_t)(ALPHABET_SIZE - best_shift);
            for(size_t i = j; i < part.size(); i += length) {
                plain[i] = shift_letter(part[i], back);
            }
            if(best_shift != current) {
                key[j] = best_shift; 
                changed = true;
            }
        }
        if(!changed) {
            break;
        }
    }
    return key;
}

static double mean_column_ic(const std::vector<uint8_t>& cipher, size_t length) {
    double sum{0.0};
    std::vector<uint8_t> column;
    column.reserve(cipher.size() / length + 1);
    for(size_t j{0}; j < length; ++j) {
        column.clear();
        for(size_t i = j; i < cipher.size(); i += length) {
            column.push_back(cipher[i]);
        }
        sum += index_of_coincidence(column);
    }
    return sum / (double)length;
}

size_t find_key_length(const std::vector<uint8_t>& cipher, size_t max_length) {
    const double threshold = RUSSIAN_IC - (RUSSIAN_IC - RANDOM_IC) / 4.0;
    std::cout << "порог индекса совпадения: " << threshold << "\n";
    for(size_t length{2}; length <= max_length; ++length) {
        double ic = mean_column_ic(cipher, length);
        std::cout << "L = " << length << ", средний IC по столбцам = " << ic << (ic >= threshold ? "  подходит\n" : "  мало\n");
        if(ic >= threshold) {
            return length;
        }
    }
    throw "длина ключа не найдена";
}

std::vector<uint8_t> beam_search(const std::vector<uint8_t>& cipher, size_t key_length,
                                 const std::vector<Quadgram>& quadgrams, size_t beam_width, size_t window) {
    size_t limit = std::min(window, cipher.size());
    std::vector<uint8_t> part(cipher.begin(), cipher.begin() + limit);
    std::vector<uint8_t> fill = hill_climb(part, std::vector<uint8_t>(key_length, 0), quadgrams, 3);
    std::vector<uint8_t> buffer;
    decrypt_into(part, fill, buffer);
    std::vector<KeyNode> beam;
    beam.push_back(KeyNode{fill, quadgram_score(buffer, quadgrams)});
    for(size_t depth{0}; depth < key_length; ++depth) {
        std::vector<KeyNode> next;
        next.reserve(beam.size() * ALPHABET_SIZE);
        for(const KeyNode& node : beam) {
            for(size_t shift{0}; shift < ALPHABET_SIZE; ++shift) {
                KeyNode child{node.key, 0.0};
                child.key[depth] = (uint8_t)shift;
                decrypt_into(part, child.key, buffer);
                child.score = quadgram_score(buffer, quadgrams);
                next.push_back(std::move(child));
            }
        }
        size_t keep = std::min(beam_width, next.size());
        std::partial_sort(next.begin(), next.begin() + keep, next.end(),
                          [](const KeyNode& a, const KeyNode& b) {return a.score > b.score;});
        next.resize(keep);
        beam = std::move(next);
    }
    return hill_climb(part, beam.front().key, quadgrams, 2);
}