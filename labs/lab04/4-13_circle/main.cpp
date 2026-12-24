#include "circle.h"
#include <iomanip>
#include <iostream>

int main()
{
    Circle a(2.0), b(0.0);
    std::cout << std::fixed << std::setprecision(4)
              << a.getArea() << '\n' << b.getArea() << '\n';
}
