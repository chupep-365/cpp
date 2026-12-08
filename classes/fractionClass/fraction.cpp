#include "fraction.h"

Fraction::Fraction(int64_t num, int64_t denum) {
    if(denum == 0) {
        throw "denun cant be 0\n";
    }
    numenator = num; // this -> num = num    -- указывает на создаваемый объект
    denumenator = denum;
    reduce();
}

Fraction::Fraction(const Fraction& a) {
    numenator = a.numenator;
    denumenator = a.denumenator;
}

void Fraction::reduce() {
    int64_t divisor = std::gcd(numenator, denumenator);
    numenator /= divisor;
    denumenator /= divisor;
}

int64_t Fraction::get_num() {
    return numenator;
}

int64_t Fraction::get_denum() {
    return denumenator;
}

void Fraction::set_num(int64_t num) {
    numenator = num;
}

void Fraction::set_denum(int64_t denum) {
    if(denum == 0) {
        throw "denum cant be 0\n";
    }
    denumenator = denum;
}

Fraction& Fraction::operator=(const Fraction& rhs) {
    if(this != &rhs) {
        numenator = rhs.numenator;
        denumenator = rhs.denumenator;
    }
    return *this;
}

std::ostream& operator<<(std::ostream& out, const Fraction& rhs) {
    out << rhs.numenator << '/' << rhs.denumenator;
    return out; 
}

Fraction Fraction::operator++(int unused) {
    Fraction temp (*this);
    numenator += denumenator;
    return temp;
}

Fraction& Fraction::operator++() {
    numenator += denumenator;
    return *this;
}

Fraction Fraction::operator+(const Fraction& rhs) {
    Fraction temp (*this);
    int64_t divisor = std::lcm(temp.denumenator, rhs.denumenator);
    temp.numenator = rhs.numenator * (divisor / rhs.denumenator) + temp.numenator * (divisor / temp.denumenator);
    temp.denumenator = divisor;
    temp.reduce(); 
    return temp;
}

bool Fraction::operator==(const Fraction& rhs) {
    if(numenator == rhs.numenator && denumenator == rhs.denumenator) {
        return true;
    }
    return false;
}

bool Fraction::operator!=(const Fraction& rhs) {
    if(*this == rhs) {
        return false;
    }
    return true;
}

bool Fraction::operator<(const Fraction& rhs) {
    return (long long)(this->numenator) * rhs.denumenator < (long long)(rhs.numenator) * this->denumenator;
}
