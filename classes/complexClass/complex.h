#ifndef COMPLEX_H
#define COMPLEX_H


#include <iosfwd>
#include <cstdint>


class Complex {
private:
    double re;
    double im;
public:
    Complex(double = 0, double = 0);
    Complex(const Complex&);
    ~Complex() = default;

    double get_re();
    double get_im();
    void set_re(double);
    void set_im(double);

    Complex& operator=(const Complex&);

    Complex operator+(const Complex&);
    Complex operator+(double);
    friend Complex operator+(double, const Complex&);

    Complex operator-(const Complex&);
    Complex operator-(double);
    friend Complex operator-(double, const Complex&);
    Complex operator-();                  // унарный минус: -z

    Complex operator*(const Complex&);
    Complex operator*(double);
    friend Complex operator*(double, const Complex&);

    Complex operator/(const Complex&);
    Complex operator/(double);
    friend Complex operator/(double, const Complex&);

    Complex& operator+=(const Complex&);
    Complex& operator-=(const Complex&);
    Complex& operator*=(const Complex&);
    Complex& operator/=(const Complex&);
    Complex& operator+=(double);
    Complex& operator-=(double);
    Complex& operator*=(double);
    Complex& operator/=(double);

    bool operator==(const Complex&);
    bool operator!=(const Complex&);

    Complex conj();           // сопряжённое: a - bi
    double norm() const;      // квадрат модуля: a*a + b*b
    double abs();             // модуль: sqrt(a*a + b*b)
    double arg();             // аргумент в [-pi; pi]
    Complex inverse();        // 1/z
    Complex pow(int64_t);     // целая степень
    bool is_zero(double eps = 1e-12);
    static Complex polar(double r, double phi);  // z = r*(cos phi + i*sin phi)

    friend std::ostream& operator<<(std::ostream&, const Complex&);
    friend std::istream& operator>>(std::istream&, Complex&);
};


#endif