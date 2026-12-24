#!/bin/zsh
cd "$(dirname "$0")" || exit 1
clang++ -std=c++17 -Wall -Wextra -pedantic main.cpp task.cpp strategy.cpp console.cpp -o planner || exit 1
echo "1  演示模式（直接回车）"
echo "2  个人模式"
read -r "mode?请选择 > "
case "$mode" in
    ""|1) ./planner --demo ;;
    2) ./planner ;;
    *) echo "选择无效。" ;;
esac
