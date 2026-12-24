#include "circle.h"
#include <cmath>
#include <stdexcept>

Circle::Circle(double r) : radius(r)
{
    if (!std::isfinite(r) || r < 0)
        throw std::invalid_argument("半径必须是非负有限数");
}

double Circle::getArea() const
{
    constexpr double pi = 3.141592653589793;
    return pi * radius * radius;
}
