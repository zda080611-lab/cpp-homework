#include <iostream>

class BaseClass
{
public:
    void fn1() const { std::cout << "BaseClass::fn1\n"; }
    virtual void fn2() const { std::cout << "BaseClass::fn2\n"; }
    virtual ~BaseClass() = default;
};

class DerivedClass : public BaseClass
{
public:
    void fn1() const { std::cout << "DerivedClass::fn1\n"; }
    void fn2() const override { std::cout << "DerivedClass::fn2\n"; }
};

int main()
{
    DerivedClass derived;
    BaseClass* basePointer = &derived;
    DerivedClass* derivedPointer = &derived;
    std::cout << "派生类对象\n";
    derived.fn1();
    derived.fn2();
    std::cout << "基类指针\n";
    basePointer->fn1();
    basePointer->fn2();
    std::cout << "派生类指针\n";
    derivedPointer->fn1();
    derivedPointer->fn2();
}
