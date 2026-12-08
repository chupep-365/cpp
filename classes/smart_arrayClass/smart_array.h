#ifndef SMART_ARRAY_H
#define SMART_ARRAY_H

#include <iosfwd>
#include <cstdint>


class Smart_array {
    private:
        int64_t* data;
        int64_t size;
        int64_t capacity;
    public:
        Smart_array();
        Smart_array(int64_t, int64_t = 0);
        Smart_array(const Smart_array&);
        Smart_array(Smart_array&&) noexcept;
        ~Smart_array();
        Smart_array& operator=(const Smart_array&);
        Smart_array& operator=(Smart_array&&);
};

#endif