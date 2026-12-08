#include "task.h"

template <class T> void init(Array<T>& arr, size_t capacity) {
    if(arr.data != nullptr) {
        throw "Массив уже инициализирован\n";
    }
    if(capacity == 0) {
        throw "Вместимость должна быть больше 0!\n";
    }
    arr.data = new T[capacity]{};
    arr.size = 0;
    arr.capacity = capacity;
}

template <class T> void destroy(Array<T>& arr) {
    if(arr.data != nullptr) {
        delete[] arr.data;
        arr.data = nullptr;
    }        
    arr.size = 0;
    arr.capacity = 0;
}

template <class T> void resize(Array<T>& arr, size_t new_capacity) {
    if(new_capacity <= arr.capacity) {
        return;
    }
    T* temp = new T[new_capacity]{};
    for(size_t i{}; i < arr.size; ++i) {
        temp[i] = arr.data[i];
    }
    delete[] arr.data;
    arr.data = temp;
    arr.capacity = new_capacity;
}

template <class T> void push(Array<T>& arr, const T& value) {
    if(arr.size == arr.capacity) {
        resize(arr, arr.capacity == 0 ? 2 : std::ceil(arr.capacity * 1.67));
    }
    arr.data[arr.size] = value;
    ++arr.size;
}

template <class T> void copy(const Array<T>& src, Array<T>& dst) {
    if(dst.capacity < src.size) {
        resize(dst, src.size);
    }
    for(size_t i{}; i < src.size; ++i) {
        dst.data[i] = src.data[i];
    }
    dst.size = src.size;
}

template <class T> void print(const Array<T>& arr, const char* title) {
    std::cout << title << '\n';
    for(size_t i{}; i < arr.size; ++i) {
        std::cout << arr.data[i] << ' ';
    }
    std::cout << '\n';
}

void is_open(std::ifstream& fin) {
    if(!fin.good()) {
        throw "\nFile doesnt exist!\n";
    }
    if(!fin) {
        throw "\nCant open file!\n";
    }
    if(fin.peek() == EOF) {
        throw "\nFile is empty!\n";
    }
    return;
}

bool is_number(const std::string& word) {
    if(word.empty()) {
        return false;
    }
    size_t beg{};
    if(word[0] == '-' || word[0] == '+') {
        beg = 1;
    }
    if(beg == word.length()) {   
        return false;
    }
    for(size_t i{beg}; i < word.length(); ++i) {
        if(word[i] < '0' || word[i] > '9') {
            return false;
        }
    }
    return true;
}

size_t digit_count(int64_t number) {
    if(number == 0) {
        return 1;
    }
    size_t count{};
    while(number != 0) {
        number /= 10;
        ++count;
    }
    return count;
}

void read_numbers(std::ifstream& fin, Array<int64_t>& arr) {
    std::string delims{};
    std::getline(fin, delims);
    if(delims.empty()) {
        throw "Нет разделителей\n";
    }
    std::string temp{};
    std::string word{};
    size_t beg{}, end{};
    while(std::getline(fin, temp)) {
        beg = temp.find_first_not_of(delims);
        while(beg != std::string::npos) {
            end = temp.find_first_of(delims, beg);
            if(end == std::string::npos) {
                end = temp.length();
            }
            word = temp.substr(beg, end - beg);
            if(is_number(word)) {
                push(arr, (int64_t)std::stoll(word));
            }
            beg = temp.find_first_not_of(delims, end);
        }
    }
}

// по убыванию количества цифр
void sort_by_digits(Array<int64_t>& arr) {
    for(size_t i{}; i + 1 < arr.size; ++i) {
        for(size_t j{}; j + 1 < arr.size - i; ++j) {
            if(digit_count(arr.data[j]) < digit_count(arr.data[j + 1])) {
                int64_t temp = arr.data[j];
                arr.data[j] = arr.data[j + 1];
                arr.data[j + 1] = temp;
            }
        }
    }
}

// лексема состоит только из букв
bool is_word(const std::string& word) {
    if(word.empty()) {
        return false;
    }
    for(size_t i{}; i < word.length(); ++i) {
        if(!((word[i] >= 'a' && word[i] <= 'z') || (word[i] >= 'A' && word[i] <= 'Z'))) {
            return false;
        }
    }
    return true;
}

void read_words(std::ifstream& fin, Array<std::string>& arr) {
    std::string delims{};
    std::getline(fin, delims);
    if(delims.empty()) {
        throw "Нет разделителей\n";
    }
    std::string temp{};
    std::string word{};
    size_t beg{}, end{};
    while(std::getline(fin, temp)) {
        beg = temp.find_first_not_of(delims);
        while(beg != std::string::npos) {
            end = temp.find_first_of(delims, beg);
            if(end == std::string::npos) {
                end = temp.length();
            }
            word = temp.substr(beg, end - beg);
            if(is_word(word)) {
                push(arr, word);
            }
            beg = temp.find_first_not_of(delims, end);
        }
    }
}

bool lex_words(const std::string& a, const std::string& b) {
    return (strcmp(a.c_str(), b.c_str()) > 0);
}

template <class T> void my_swap(T& a, T& b) {
    T temp = a;
    a = b;
    b = temp;
}

template <class T> void quick_sort_part(Array<T>& arr, size_t first, size_t last, bool (*compare)(const T&, const T&)) {
    if(first >= last) {
        return;
    }
    T pivot = arr.data[last];       
    size_t i{first};                
    for(size_t j{first}; j < last; ++j) {
        if(!compare(pivot, arr.data[j])) {   
            my_swap(arr.data[i], arr.data[j]);
            ++i;
        }
    }
    my_swap(arr.data[i], arr.data[last]);  
    if(i > first) {
        quick_sort_part(arr, first, i - 1, compare);
    }
    if(i < last) {
        quick_sort_part(arr, i + 1, last, compare);
    }
}

template <class T> void myQuickSort(Array<T>& arr, bool (*compare)(const T&, const T&)) {
    if(compare == nullptr) {
        throw "Не задана функция сравнения!\n";
    }
    if(arr.size < 2) {
        return;
    }
    quick_sort_part(arr, 0, arr.size - 1, compare);
}

bool less_int64(const int64_t& a, const int64_t& b) {
    return a < b;
}

bool greater_int64(const int64_t& a, const int64_t& b) {
    return a > b;
}

bool digits_greater(const int64_t& a, const int64_t& b) {
    return digit_count(a) > digit_count(b);
}

bool less_string(const std::string& a, const std::string& b) {
    return a < b;
}

bool greater_string(const std::string& a, const std::string& b) {
    return a > b;
}



template void myQuickSort<int64_t>(Array<int64_t>&, bool (*)(const int64_t&, const int64_t&));
template void myQuickSort<std::string>(Array<std::string>&, bool (*)(const std::string&, const std::string&));
template void init<int64_t>(Array<int64_t>&, size_t);
template void destroy<int64_t>(Array<int64_t>&);
template void resize<int64_t>(Array<int64_t>&, size_t);
template void push<int64_t>(Array<int64_t>&, const int64_t&);
template void copy<int64_t>(const Array<int64_t>&, Array<int64_t>&);
template void print<int64_t>(const Array<int64_t>&, const char*);
template void init<std::string>(Array<std::string>&, size_t);
template void destroy<std::string>(Array<std::string>&);
template void resize<std::string>(Array<std::string>&, size_t);
template void push<std::string>(Array<std::string>&, const std::string&);
template void copy<std::string>(const Array<std::string>&, Array<std::string>&);
template void print<std::string>(const Array<std::string>&, const char*);