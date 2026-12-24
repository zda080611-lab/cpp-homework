# 实验 01　上机实验操作

对应课件第 19、27 至 32 页。三个源文件分别编译，每个小项目各有一个 `main()`。

| 文件 | 内容 | 运行结果示例 |
| --- | --- | --- |
| [01_hello_example.cpp](01_hello_example.cpp) | 按课件示例练习编译运行 | `Hello World` |
| [02_calculator.cpp](02_calculator.cpp) | 四则运算与单步调试练习 | `3 + 5` 得 8，`8 / 0` 提示除数不能为 0 |
| [03_hello_world.cpp](03_hello_world.cpp) | 独立工程与标准输出 | `Hello world` |

在本目录下编译运行。计算器每行输入一个表达式，用 `0 $ 0` 或结束输入来退出。

```sh
c++ -std=c++17 -Wall -Wextra -g 02_calculator.cpp -o calculator
./calculator
c++ -std=c++17 -Wall -Wextra 03_hello_world.cpp -o hello
./hello
```

在 Visual Studio 中，每个题创建一个 C++ 控制台项目，添加对应的源文件，生成后运行。调试计算器时，在 `calculator.calculate(...)` 处设置断点，输入 `3 + 5`，进入函数查看 `left`、`op`、`right`，再返回主函数查看 `result`。实际编译和运行在 macOS 上使用 Apple Clang 21.0.0 完成。
