#include <iostream>

int main()
{
    int score;
    if (!(std::cin >> score) || score < 0 || score > 10)
    {
        std::cerr << "请输入 0 到 10 的整数评分\n";
        return 1;
    }
    if (score >= 9)
        std::cout << "你认为电影经典\n";
    else if (score >= 7)
        std::cout << "你认为电影非常好\n";
    else if (score >= 5)
        std::cout << "你认为电影一般\n";
    else
        std::cout << "你认为电影烂片\n";
}
