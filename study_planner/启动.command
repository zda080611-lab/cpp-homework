#!/bin/zsh
cd "$(dirname "$0")" || exit 1
echo "正在编译学习任务安排系统…"
if ! clang++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o planner; then
    echo "编译失败，请查看上方提示。"
    read -r "?按回车关闭。"
    exit 1
fi
echo "1  演示模式（10 项样例任务）"
echo "2  个人模式（使用自己的任务库）"
read -r "choice?请选择，直接回车进入演示模式 > "
case "$choice" in
    ""|1) ./planner --demo ;;
    2) ./planner ;;
    *) echo "未选择运行模式。" ;;
esac
