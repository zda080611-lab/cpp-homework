#include <iostream>

bool isNarcissistic(int number)
{
    if (number < 100 || number > 999)
        return false;
    int a = number / 100;
    int b = number / 10 % 10;
    int c = number % 10;
    return a * a * a + b * b * b + c * c * c == number;
}

int main()
{
    int number;
    if (!(std::cin >> number) || number < 100 || number > 999)
    {
        std::cerr << "请输入三位正整数\n";
        return 1;
    }
    std::cout << (isNarcissistic(number) ? "是水仙花数" : "不是水仙花数") << '\n';
    std::cout << "全部三位水仙花数：";
    for (int i = 100; i <= 999; ++i)
    {
        if (isNarcissistic(i))
            std::cout << ' ' << i;
    }
    std::cout << '\n';
}
