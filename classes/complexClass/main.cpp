#include "complex.h"
#include <iostream>

int main() {
    Complex a(3, 4);
    Complex b(1, -2);

    std::cout << a << '\n'                 // 3 + 4i
              << a + b << '\n'             // 4 + 2i
              << a * b << '\n'             // 11 - 2i
              << a / b << '\n'             // -1 + 2i
              << a.conj() << '\n'          // 3 - 4i
              << a.abs() << '\n'           // 5
              << a.norm() << '\n'          // 25
              << a.arg() << '\n'           // 0.927295
              << a.inverse() << '\n'       // 0.12 - 0.16i
              << 2.0 + a << '\n'           // 5 + 4i
              << 2.0 * a << '\n'           // 6 + 8i
              << Complex(1, 1).pow(8) << '\n';  // 16 + 0i
    return 0;
}