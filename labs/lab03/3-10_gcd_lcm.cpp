#include <iostream>

long long gcd(long long a, long long b)
{
    while (b != 0)
    {
        const long long remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

long long lcm(long long a, long long b)
{
    return a == 0 || b == 0 ? 0 : a / gcd(a, b) * b;
}

int main()
{
    int a, b;
    if (!(std::cin >> a >> b))
        return 1;
    long long x = a;
    long long y = b;
    if (x < 0)
        x = -x;
    if (y < 0)
        y = -y;
    std::cout << "最大公约数：" << gcd(x, y) << '\n'
              << "最小公倍数：" << lcm(x, y) << '\n';
}
