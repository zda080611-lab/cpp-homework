#include <iostream>
#include <limits>

int main()
{
    int count, digit;
    if (!(std::cin >> count >> digit) || count <= 0 || digit < 1 || digit > 9)
    {
        std::cerr << "请输入正整数 n 和一位数字 a（1 至 9）\n";
        return 1;
    }
    long long term = 0;
    long long total = 0;
    const auto maximum = std::numeric_limits<long long>::max();
    for (int i = 0; i < count; ++i)
    {
        if (term > (maximum - digit) / 10)
        {
            std::cerr << "数列项超出整数范围\n";
            return 1;
        }
        term = term * 10 + digit;
        if (total > maximum - term)
        {
            std::cerr << "数列和超出整数范围\n";
            return 1;
        }
        total += term;
    }
    std::cout << total << '\n';
}
