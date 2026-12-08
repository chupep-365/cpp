#include "complex.h"
#include <iostream>
#include <cmath>

Complex::Complex(double real, double imag) {
    this->re = real;
    this->im = imag;
}

Complex::Complex(const Complex& that) {
    this->re = that.re;
    this->im = that.im;
}

double Complex::get_re() {
    return this->re;
}

double Complex::get_im() {
    return this->im;
}

void Complex::set_re(double real) {
    this->re = real;
}

void Complex::set_im(double imag) {
    this->im = imag;
}

Complex& Complex::operator=(const Complex& rhs) {
    if(this != &rhs) {
        this->re = rhs.re;
        this->im = rhs.im;
    }
    return *this;
}

Complex Complex::operator+(const Complex& rhs) {
    Complex temp(*this);
    temp.re += rhs.re;
    temp.im += rhs.im;
    return temp;
}

Complex Complex::operator+(double value) {
    Complex temp(*this);
    temp.re += value;
    return temp;
}

Complex operator+(double lhs, const Complex& rhs) {
    Complex temp(lhs + rhs.re, rhs.im);
    return temp; 
}

Complex Complex::operator-(const Complex& rhs) {
    Complex temp(*this);
    temp.re -= rhs.re;
    temp.im -= rhs.im;
    return temp;
}

Complex Complex::operator-(double value) {
    Complex temp(*this);
    temp.re -= value;
    return temp;
}

Complex operator-(double lhs, const Complex& rhs) {
    return Complex(lhs) - rhs; 
}

Complex Complex::operator-() {
    Complex temp(-this->re, -this->im);
    return temp;
}

Complex Complex::operator*(const Complex& rhs) {
    Complex temp;
    temp.re = this->re * rhs.re - this->im * rhs.im;
    temp.im = this->re * rhs.im + this->im * rhs.re;
    return temp;
}

Complex Complex::operator*(double value) {
    Complex temp(this->re * value, this->im * value);
    return temp;
}

Complex operator*(double lhs, const Complex& rhs) {
    Complex temp(lhs * rhs.re, lhs * rhs.im);
    return temp;
}

Complex Complex::operator/(const Complex& rhs) {
    double denominator = rhs.norm();
    if(denominator == 0) {
        throw "division by zero\n";
    }
    Complex temp;
    temp.re = (this->re * rhs.re + this->im * rhs.im) / denominator;
    temp.im = (this->im * rhs.re - this->re * rhs.im) / denominator;
    return temp;
}

Complex Complex::operator/(double value) {
    if(value == 0) {
        throw "division by zero\n";
    }
    Complex temp(this->re / value, this->im / value);
    return temp;
}

Complex operator/(double lhs, const Complex& rhs) {
    return Complex(lhs) / rhs;
}

Complex& Complex::operator+=(const Complex& rhs) {
    *this = *this + rhs;
    return *this;
}

Complex& Complex::operator-=(const Complex& rhs) {
    *this = *this - rhs;
    return *this;
}

Complex& Complex::operator*=(const Complex& rhs) {
    *this = *this * rhs;
    return *this;
}

Complex& Complex::operator/=(const Complex& rhs) {
    *this = *this / rhs;
    return *this;
}

Complex& Complex::operator+=(double value) {
    *this = *this + value;
    return *this;
}

Complex& Complex::operator-=(double value) {
    *this = *this - value;
    return *this;
}

Complex& Complex::operator*=(double value) {
    *this = *this * value;
    return *this;
}

Complex& Complex::operator/=(double value) {
    *this = *this / value;
    return *this;
}

bool Complex::operator==(const Complex& rhs) {
    return this->re == rhs.re && this->im == rhs.im;
}

bool Complex::operator!=(const Complex& rhs) {
    return !(*this == rhs);
}

bool Complex::is_zero(double eps) {
    return this->abs() <= eps;
}

Complex Complex::conj() {
    Complex temp(this->re, -this->im);
    return temp;
}

double Complex::norm() const{
    return this->re * this->re + this->im * this->im;
}

double Complex::abs() {
    return std::hypot(this->re, this->im);
}

double Complex::arg() {
    if(this->re == 0 && this->im == 0) {
        throw "arg of zero is undefined\n";
    }
    return std::atan2(this->im, this->re);
}

Complex Complex::inverse() {
    return this->conj() / this->norm();
}

Complex Complex::pow(int64_t n) {
    Complex base(*this);
    uint64_t e{};
    if(n < 0) {
        base = base.inverse(); 
        e = (uint64_t)(-(n + 1)) + 1;
    }
    else {
        e = (uint64_t)(n);
    }
    Complex result(1, 0);        
    while(e > 0) {              
        if(e % 2 == 1) {
            result = result * base;
        }
        e /= 2;
        if(e > 0) {
            base = base * base;
        }
    }
    return result;
}

Complex Complex::polar(double r, double phi) {
    Complex temp(r * std::cos(phi), r * std::sin(phi));
    return temp;
}


std::ostream& operator<<(std::ostream& out, const Complex& rhs) {
    out << rhs.re;
    if(rhs.im < 0) {
        out << " - " << -rhs.im << 'i';
    }
    else {
        out << " + " << rhs.im << 'i';
    }
    return out;
}

std::istream& operator>>(std::istream& in, Complex& rhs) {
    double real{}, imag{};
    in >> real >> imag;   
    rhs.re = real;
    rhs.im = imag;
    return in;
}