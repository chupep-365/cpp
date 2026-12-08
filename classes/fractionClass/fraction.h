#ifndef FRACTION_H
#define FRACTION_H

#include <cstdint>
#include <numeric>
#include <iostream>

class Fraction {
private:
    int64_t numenator;
    int64_t denumenator;
    void reduce();
public:
    Fraction(int64_t = 0, int64_t = 1);
    Fraction(const Fraction&);
    ~Fraction() = default;
    int64_t get_num();
    int64_t get_denum();
    void set_num(int64_t);
    void set_denum(int64_t);
    // если оператор бинарный - его вызывает левый операнд
    // если левый операнд не экземпляр нашего класса, то нужно писать friend функцию
    // в противном случае - метод
    Fraction& operator=(const Fraction&);
    Fraction operator+(const Fraction&);
    Fraction operator+(const int64_t);
    friend Fraction operator+(const Fraction&);
    friend std::ostream& operator<<(std::ostream&, const Fraction&);
    Fraction operator++(int); // постфиксный, int не используется
    Fraction& operator++(); 
    bool operator<(const Fraction&);
    bool operator!=(const Fraction&);
    bool operator>(const Fraction&);
    bool operator==(const Fraction&);
    bool operator>=(const Fraction&);
    bool operator<=(const Fraction&);
};


#endif