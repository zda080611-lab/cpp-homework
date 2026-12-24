#include "tree.h"
#include <limits>
#include <stdexcept>

Tree::Tree(int years) : ages(0)
{
    grow(years);
}

void Tree::grow(int years)
{
    if (years < 0 || years > std::numeric_limits<int>::max() - ages)
        throw std::out_of_range("树龄增长值超出范围");
    ages += years;
}

int Tree::age() const
{
    return ages;
}
