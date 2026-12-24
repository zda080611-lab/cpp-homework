#include <iostream>

class Calculator
{
public:
    bool calculate(double left, char op, double right, double& result) const
    {
        switch (op)
        {
        case '+': result = left + right; return true;
        case '-': result = left - right; return true;
        case '*': result = left * right; return true;
        case '/':
            if (right != 0)
            {
                result = left / right;
                return true;
            }
            return false;
        default: return false;
        }
    }
};

int main()
{
    Calculator calculator;
    double left, right, result;
    char op;
    // 每行输入一个表达式。把断点设在 calculate 调用处，可以单步进入。
    while (std::cin >> left >> op >> right && op != '$')
    {
        if (calculator.calculate(left, op, right, result))
            std::cout << "Result is: " << result << '\n';
        else if (op == '/')
            std::cout << "除数不能为 0\n";
        else
            std::cout << "未知运算符\n";
    }
}
