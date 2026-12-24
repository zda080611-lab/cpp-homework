#include <iostream>
#include <limits>
#include <stdexcept>

short divide(unsigned short numerator, unsigned short denominator)
{
    if (denominator == 0)
        return -1;
    const auto quotient = numerator / denominator;
    if (quotient > std::numeric_limits<short>::max())
        throw std::overflow_error("商超过 short 的范围");
    return static_cast<short>(quotient);
}

int main()
{
    long a, b;
    const auto maximum = std::numeric_limits<unsigned short>::max();
    if (!(std::cin >> a >> b) || a < 0 || b < 0 || a > maximum || b > maximum)
    {
        std::cerr << "请输入两个 unsigned short 范围内的整数\n";
        return 1;
    }
    try
    {
        std::cout << divide(static_cast<unsigned short>(a), static_cast<unsigned short>(b)) << '\n';
    }
    catch (const std::overflow_error& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
