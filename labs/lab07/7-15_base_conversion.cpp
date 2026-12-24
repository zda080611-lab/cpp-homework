#include <iostream>

struct Base1 { int x = 1; };
struct Base2 { float y = 2.0f; };
struct Derived : Base1, Base2 {};

int main()
{
    Derived* derived = new Derived;
    // 保留派生类类型，转换时编译器能定位正确的 Base2 子对象。
    const Base2* base2 = derived;
    std::cout << derived->y << ' ' << base2->y << '\n';
    delete derived;  // 通过原来的派生类指针释放整块对象。
}
