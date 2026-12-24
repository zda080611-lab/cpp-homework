# 实验 02　C++ 简单程序设计

对应课件第 38 页。六道编号题和两道附加题分别存成可独立编译的程序。

| 题目 | 源文件 | 输入与验收结果 |
| --- | --- | --- |
| 1 分段奖金 | [01_bonus.cpp](01_bonus.cpp) | 以元输入 `150000`，得 `13750.00`。输入 `1000000`，得 `39500.00` |
| 2 电影评分 | [02_movie_score.cpp](02_movie_score.cpp) | 整数 `7` 得“你认为电影非常好”，`5` 得“一般” |
| 3 回文数 | [03_palindrome.cpp](03_palindrome.cpp) | `12321` 是回文数，`10` 不是。负数按非回文处理 |
| 4 水仙花数 | [04_narcissistic.cpp](04_narcissistic.cpp) | 输入 `153` 会给出判断，随后列出 `153 370 371 407` |
| 5 数列求和 | [05_repeated_digit_sum.cpp](05_repeated_digit_sum.cpp) | 按 `n a` 输入 `3 2`，得 `246` |
| 6 乘法口诀 | [06_multiplication_table.cpp](06_multiplication_table.cpp) | 无需输入，第九行以 `9*9=81` 结尾 |
| 附加题 兔子 | [07_rabbits.cpp](07_rabbits.cpp) | 无需输入，逐月给出对数和只数。第 20 月有 6765 对、13530 只 |
| 附加题 猴子吃桃 | [08_peaches.cpp](08_peaches.cpp) | 无需输入，倒推得第一天摘了 1534 个 |

每段利润分开计提，达到更高档位只影响超出上限的那部分。数列题每次将上一项乘 10 再加数字，并在运算前检查整型范围。

```sh
c++ -std=c++17 -Wall -Wextra 01_bonus.cpp -o bonus
printf '150000\n' | ./bonus
```
