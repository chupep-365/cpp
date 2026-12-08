#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include "quadgram_model.h"

size_t find_key_length(const std::vector<uint8_t>&, size_t);
std::vector<uint8_t> beam_search(const std::vector<uint8_t>&, size_t, const std::vector<Quadgram>&, size_t, size_t);
std::vector<uint8_t> decrypt(const std::vector<uint8_t>&, const std::vector<uint8_t>&);