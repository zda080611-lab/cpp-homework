#include <iostream>

int main()
{
    long long number;
    if (!(std::cin >> number))
    {
        std::cerr << "请输入整数\n";
        return 1;
    }
    if (number < 0)
    {
        std::cout << "不是回文数\n";
        return 0;
    }

    // 只反转后半段，避免反转整个大整数时溢出。
    long long right = 0;
    bool palindrome = false;
    if (number == 0 || number % 10 != 0)
    {
        while (number > right)
        {
            right = right * 10 + number % 10;
            number /= 10;
        }
        palindrome = (number == right || number == right / 10);
    }
    std::cout << (palindrome ? "是回文数" : "不是回文数") << '\n';
}
