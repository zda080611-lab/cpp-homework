#include <iostream>

int main()
{
    int peaches = 1;
    // 前一天吃之前的数量，是今天早上数量加 1 后的两倍。
    for (int day = 9; day >= 1; --day)
        peaches = 2 * (peaches + 1);
    std::cout << peaches << '\n';
}
