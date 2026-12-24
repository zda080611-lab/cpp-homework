#include <iostream>

int fn1()
{
    int* p = new int(5);
    // 返回的是整数副本，可以在返回前释放原来的动态对象。
    int result = *p;
    delete p;
    return result;
}

int main()
{
    int a = fn1();
    std::cout << "the value of a is: " << a << '\n';
}
