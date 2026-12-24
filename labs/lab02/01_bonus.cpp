#include <cmath>
#include <iomanip>
#include <iostream>

int main()
{
    double profit;
    if (!(std::cin >> profit) || !std::isfinite(profit) || profit < 0)
    {
        std::cerr << "请输入非负利润（元）\n";
        return 1;
    }

    const double upper[] = {100000, 200000, 400000, 600000, 1000000};
    const double rate[] = {0.10, 0.075, 0.05, 0.03, 0.015};
    double lower = 0;
    double bonus = 0;
    for (int i = 0; i < 5 && profit > lower; ++i)
    {
        const double end = profit < upper[i] ? profit : upper[i];
        bonus += (end - lower) * rate[i];
        lower = end;
    }
    if (profit > 1000000)
        bonus += (profit - 1000000) * 0.01;
    std::cout << std::fixed << std::setprecision(2) << bonus << '\n';
}
