#include <iostream>

int main()
{
    // 原题的 p 尚未指向有效对象。先创建对象，再把地址存给 p。
    int value = 0;
    int* p = &value;
    *p = 9;
    std::cout << "the value at p: " << *p << '\n';
}
