#include "friend_classes.h"
#include <iostream>

int main()
{
    X x;
    Y y;
    Z z;
    std::cout << x.value() << '\n';
    y.g(&x);
    std::cout << x.value() << '\n';
    z.f(&x);
    std::cout << x.value() << '\n';
    h(&x);
    std::cout << x.value() << '\n';
}
