#include "data_type.h"
#include <iostream>

int main()
{
    DataType a('A'), b(42), c(3.25);
    a.show(std::cout);
    b.show(std::cout);
    c.show(std::cout);
}
