#include <iostream>

int main()
{
    int earlier = 0;
    int pairs = 1;
    std::cout << "月份 对数 只数\n";
    for (int month = 1; month <= 20; ++month)
    {
        std::cout << month << ' ' << pairs << ' ' << 2 * pairs << '\n';
        const int next = earlier + pairs;
        earlier = pairs;
        pairs = next;
    }
}
