#include "tree.h"
#include <iostream>
#include <stdexcept>

int main()
{
    Tree tree(3);
    std::cout << tree.age() << '\n';
    tree.grow(2);
    std::cout << tree.age() << '\n';
    try
    {
        tree.grow(-1);
    }
    catch (const std::out_of_range&)
    {
        std::cout << "拒绝负增长，当前树龄 " << tree.age() << '\n';
    }
}
