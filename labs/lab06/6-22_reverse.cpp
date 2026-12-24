#include <iostream>
#include <string>
#include <utility>

// 区间左闭右开。空串也可直接传入，不会出现无符号下标减一越界。
void reverseRange(std::string& s, std::size_t first, std::size_t last)
{
    if (last - first <= 1)
        return;
    std::swap(s[first], s[last - 1]);
    reverseRange(s, first + 1, last - 1);
}

void reverse(std::string& s)
{
    reverseRange(s, 0, s.size());
}

int main()
{
    std::string s;
    if (!std::getline(std::cin, s))
        return 1;
    if (s.size() > 8192)
    {
        std::cerr << "输入过长，递归示例上限为 8192 字节\n";
        return 1;
    }
    reverse(s);
    std::cout << s << '\n';
}
