#include "task.h"

int main() {
    Array<int64_t> allNumbers{};
    Array<int64_t> sortedNumbers{};
    try
    {
        init(allNumbers, 4);
        std::ifstream fin("Numbers.txt");
        is_open(fin);
        read_numbers(fin, allNumbers);
        fin.close();
        if(allNumbers.size == 0) {
            std::cout << "Целых чисел в файле нет.\nРешения нет.\n";
        }
        else {
            print(allNumbers, "allNumbers:");
            init(sortedNumbers, allNumbers.size);
            copy(allNumbers, sortedNumbers);
            sort_by_digits(sortedNumbers);
            print(sortedNumbers, "Копия по убыванию количества цифр:");
        }
    }
    catch(const char* code)
    {
        std::cout << code;
    }
    destroy(allNumbers);
    destroy(sortedNumbers);
    Array<std::string> typesOfAnimals{};
    Array<std::string> sortedWords{};
    try
    {
        init(typesOfAnimals, 4);
        std::ifstream fin("Strings.txt");
        is_open(fin);
        read_words(fin, typesOfAnimals);
        fin.close();
        if(typesOfAnimals.size == 0) {
            std::cout << "Слов из одних букв в файле нет.\nЗадание не имеет решения.\n";
        }
        else {

            print(typesOfAnimals, "typesOfAnimals:");
            init(sortedWords, typesOfAnimals.size);
            copy(typesOfAnimals, sortedWords);
            myQuickSort(sortedWords, less_string);
            print(sortedWords, "По алфавиту:");
        }
    }
    catch(const char* code)
    {
        std::cout << code;
    }
    destroy(typesOfAnimals);
    return 0;
}