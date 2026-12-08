#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include "quadgram_model.h"
#include "vigenere_solver.h"

int main() {
    const std::string cipher_path = "ciphertext.txt";
    const std::string quadgram_path = "quadgrams.txt";
    const std::string plain_path = "plaintext.txt";
    const size_t max_key_length = 32;
    const size_t beam_width = 100;
    const size_t window = 2000; // сколько букв текста использует поиск

    try {
        std::vector<Quadgram> quadgrams = load_quadgrams(quadgram_path);
        std::vector<uint8_t> cipher = read_letters(cipher_path);
        if(cipher.size() < 4) {
            throw "в ciphertext.txt слишком мало букв";
        }
        std::cout << "букв в шифртексте: " << cipher.size() << "\n";
        size_t length = find_key_length(cipher, max_key_length);
        std::vector<uint8_t> key = beam_search(cipher, length, quadgrams, beam_width, window);
        std::vector<uint8_t> plain = decrypt(cipher, key);
        std::string text = letters_to_text(plain);
        std::ofstream out(plain_path, std::ios::binary);
        if(!out) {
            throw "не удалось создать " + plain_path;
        }
        out << text;
        std::cout << "длина ключа: " << length << "\n";
        std::cout << "ключ: " << letters_to_text(key) << "\n";
        std::cout << "открытый текст:\n" << text << "\n";
        std::cout << "текст записан в " << plain_path << "\n";
    } 
    catch(const char* error) {
        std::cout << "ошибка: " << error << "\n";
        return 1;
    } 
    catch(const std::string& error) {
        std::cout << "ошибка: " << error << "\n";
        return 1;
    }
    return 0;
}