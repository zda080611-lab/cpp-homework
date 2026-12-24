#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

int getPower(int x, int y)
{
    if (y < 0)
        return 0;
    if (y == 0)
        return 1;

    long long half = getPower(x, y / 2);
    long long value = half * half;
    if (value > std::numeric_limits<int>::max() && y % 2 == 0)
        throw std::overflow_error("整型幂超出 int 范围");
    if (y % 2 != 0)
    {
        // 若平方已经超出 int，只有极窄的负边界仍可能有效。
        const long long limit = x < 0 ? -static_cast<long long>(std::numeric_limits<int>::min())
                                     : std::numeric_limits<int>::max();
        const long long magnitude = x < 0 ? -static_cast<long long>(x) : x;
        if (magnitude != 0 && value > limit / magnitude)
            throw std::overflow_error("整型幂超出 int 范围");
        value *= x;
    }
    return static_cast<int>(value);
}

double getPower(double x, int y)
{
    if (y == 0)
        return 1.0;
    if (y < 0)
    {
        if (x == 0)
            throw std::domain_error("0 的负整数次幂无定义");
        // y + 1 再取反，即使 y 是最小 int 也不会溢出。
        return getPower(1.0 / x, -(y + 1)) / x;
    }
    double half = getPower(x, y / 2);
    double value = half * half;
    return y % 2 == 0 ? value : value * x;
}

int main()
{
    int a, exponent;
    double b;
    if (!(std::cin >> a >> b >> exponent) || !std::isfinite(b))
        return 1;

    std::cout << std::setprecision(12);
    try
    {
        int value = getPower(a, exponent);
        std::cout << "整型结果：" << value << '\n';
    }
    catch (const std::overflow_error& error)
    {
        std::cout << error.what() << '\n';
    }
    try
    {
        double value = getPower(b, exponent);
        std::cout << "实型结果：" << value << '\n';
        value = getPower(static_cast<double>(a), exponent);
        std::cout << "a 转为 double 后：" << value << '\n';
    }
    catch (const std::domain_error& error)
    {
        std::cout << error.what() << '\n';
    }
}
