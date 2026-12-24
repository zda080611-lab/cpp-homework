#include "complex.h"

Complex::Complex(double r, double i) : real(r), imag(i) {}

void Complex::add(const Complex& other)
{
    real += other.real;
    imag += other.imag;
}

void Complex::show(std::ostream& out) const
{
    if (imag < 0)
        out << real << imag << "i\n";
    else
        out << real << '+' << imag << "i\n";
}
