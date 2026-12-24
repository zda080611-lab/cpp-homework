#include <iostream>

int main()
{
    int arr[] = {1, 2, 3};
    // 指针类型保持为 int*，给实际存在的 int 对象赋值。
    int* first = &arr[0];
    *first = 5;
    std::cout << arr[0] << ' ' << arr[1] << ' ' << arr[2] << '\n';

    // 需要 double 时，转换数值并放进独立的 double 对象。
    double realValue = static_cast<double>(arr[0]);
    std::cout << "double 值：" << realValue << '\n';
}
