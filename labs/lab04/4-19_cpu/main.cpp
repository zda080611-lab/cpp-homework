#include "cpu.h"
#include <iostream>
#include <stdexcept>

int main()
{
    CPU(3000, 64, 4, true).show(std::cout);
    CPU(1800, 32, 2, false).show(std::cout);
    CPU(900, 32, 1, false).show(std::cout);
    std::cout << "sizeof(CPU) = " << sizeof(CPU) << '\n';

    try
    {
        CPU invalid(3001, 64, 4, true);
        invalid.show(std::cout);
    }
    catch (const std::invalid_argument&)
    {
        std::cout << "拒绝 3001 MHz\n";
    }
}
