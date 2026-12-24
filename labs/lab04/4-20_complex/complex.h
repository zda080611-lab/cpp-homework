#ifndef COMPLEX_H
#define COMPLEX_H
#include <iostream>

class Complex
{
public:
    // 保留隐式转换，所以 Complex c2 = 4.5 合法。
    Complex(double real = 0, double imag = 0);
    void add(const Complex& other);
    void show(std::ostream& out = std::cout) const;

private:
    double real, imag;
};
#endif
