#include <iostream>

bool isPrime(int n)
{
    if (n < 2)
        return false;
    for (int divisor = 2; divisor <= n / divisor; ++divisor)
    {
        if (n % divisor == 0)
            return false;
    }
    return true;
}

int main()
{
    int number;
    if (!(std::cin >> number))
        return 1;
    std::cout << (isPrime(number) ? "是质数" : "不是质数") << '\n';
}
