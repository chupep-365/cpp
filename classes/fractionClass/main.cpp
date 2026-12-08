#include "fraction.h"

int main() {
    Fraction drob(34, 68);
    std::cout << drob << '\n';
    std::cout << ++drob << '\n';
    std::cout << drob << '\n';
    std::cout << drob++ << '\n';
    std::cout << drob << '\n';
    Fraction drob2(24, 54);
    drob = drob + drob2;
    std::cout << drob << ' ' << drob2 << '\n';
}