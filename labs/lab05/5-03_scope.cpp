#include <iostream>

int x = 5;
int y = 7;

void myFunction()
{
    int y = 10;  // 同名局部变量隐藏函数外定义的 y。
    std::cout << "x from myFunction: " << x << "\ny from myFunction: " << y << "\n\n";
}

int main()
{
    std::cout << "x from main: " << x << "\ny from main: " << y << "\n\n";
    myFunction();
    std::cout << "Back from myFunction!\n\n"
              << "x from main: " << x << "\ny from main: " << y << '\n';
}
