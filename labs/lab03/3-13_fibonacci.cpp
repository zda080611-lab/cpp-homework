#include <iostream>

unsigned long long fibonacci(int n, unsigned long long (&saved)[94])
{
    if (n <= 2)
        return 1;
    if (saved[n] == 0)
        saved[n] = fibonacci(n - 1, saved) + fibonacci(n - 2, saved);
    return saved[n];
}

int main()
{
    int n;
    if (!(std::cin >> n) || n < 1 || n > 93)
    {
        std::cerr << "请输入 1 到 93 的项号\n";
        return 1;
    }
    unsigned long long saved[94]{};
    std::cout << fibonacci(n, saved) << '\n';
}
