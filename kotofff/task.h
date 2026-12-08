#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cmath>
#include <cstring>

template <class T> struct Array
{
    T* data{nullptr};
    size_t size{};
    size_t capacity{};
};

template <class T> void init(Array<T>&, size_t);
template <class T> void destroy(Array<T>&);
template <class T> void resize(Array<T>&, size_t);
template <class T> void push(Array<T>&, const T&);
template <class T> void copy(const Array<T>&, Array<T>&);
template <class T> void print(const Array<T>&, const char*);

void is_open(std::ifstream&);
bool is_number(const std::string&);
size_t digit_count(int64_t);
void read_numbers(std::ifstream&, Array<int64_t>&);
void sort_by_digits(Array<int64_t>&);
bool is_word(const std::string&);
void read_words(std::ifstream&, Array<std::string>&);

template <class T> void quick_sort_part(Array<T>&, size_t, size_t, bool (*)(const T&, const T&));
template <class T> void myQuickSort(Array<T>&, bool (*)(const T&, const T&));
template <class T> void my_swap(T&, T&);


// функции сравнения (компараторы) 
bool less_int64(const int64_t&, const int64_t&);
bool greater_int64(const int64_t&, const int64_t&);
bool digits_greater(const int64_t&, const int64_t&);
bool less_string(const std::string&, const std::string&);
bool greater_string(const std::string&, const std::string&);
bool lex_words(const std::string&, const std::string&);