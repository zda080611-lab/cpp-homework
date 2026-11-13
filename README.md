# C++ 练习作业

按日期归档的 C++ 课堂练习。

## 11.13Q1.cpp — 静态成员变量与静态成员函数

`Cat` 类用 `static int numOfCats` 统计已创建的对象个数，构造函数中自增。
- 静态成员属于类而非对象，需要在类外定义初始化：`int Cat::numOfCats = 0;`
- 静态成员函数没有 `this` 指针，不能用 `const` 修饰，可通过 `Cat::getNumOfCats()` 或任意对象调用。
- 输出：0 → 2 → 3

## 11.13Q2.cpp — 友元（friend）

演示三种友元形式，以及前向声明解决循环依赖：
- `friend void Y::g(X*);` —— 另一个类的成员函数作为友元
- `friend class Z;` —— 整个类作为友元
- `friend void h(X*);` —— 全局函数作为友元
- `i` 为私有成员，只有友元可直接修改；类外函数用 `inline` 定义以避免多重定义。
- 输出：0 → 1 → 6 → 16

## 编译

```bash
g++ -std=c++17 -Wall -Wextra 11.13Q1.cpp -o q1 && ./q1
g++ -std=c++17 -Wall -Wextra 11.13Q2.cpp -o q2 && ./q2
```
