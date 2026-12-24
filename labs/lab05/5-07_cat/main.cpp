#include "cat.h"
#include <iostream>

int main()
{
    std::cout << Cat::getNumOfCats() << '\n';
    {
        Cat first;
        Cat second(first);
        std::cout << Cat::getNumOfCats() << '\n';
    }
    std::cout << Cat::getNumOfCats() << '\n';
}
