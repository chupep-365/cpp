#include "smart_array.h"
#include <cmath>

Smart_array::Smart_array():size(10), capacity(10), data(new int64_t[size]{}) {}

Smart_array::Smart_array(int64_t size, int64_t value) {
    if(size <= 0) {
        throw "size must be positive\n";
    }
    this->size = size;
    this->capacity = std::ceil(size * 1.67);
    this->data = new int64_t [capacity];
    for(int64_t i{}; i < capacity; ++i) {
        if(i < size) {
            data[i] = value;
            continue;
        }
        data[i] = 0;
    }
}

Smart_array::Smart_array(const Smart_array& that):size(that.size), capacity(that.capacity) {
    this->data = new int64_t[capacity];
    for(int64_t i{}; i < capacity; ++i) {
        this->data[i] = that.data[i];
    }
}

Smart_array::Smart_array(Smart_array&& that) noexcept: size(that.size), capacity(that.capacity), data(that.data) {
    that.size = 0;
    that.capacity = 0;
    that.data = nullptr;
}

Smart_array::~Smart_array() {
    if(data != nullptr) {
        delete[] data;
        data = nullptr;
    }
}

Smart_array& Smart_array::operator=(const Smart_array& rhs) {
    if(this != &rhs) {
        this->capacity = rhs.capacity;
        this->size = rhs.size;
        for(int64_t i{}; i < capacity; ++i) {
            this->data[i] = rhs.data[i];
        }
    }
}
