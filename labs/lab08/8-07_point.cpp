#include <iostream>

class Point
{
public:
    Point(int x, int y) : x(x), y(y) {}

    Point& operator++()
    {
        ++x;
        ++y;
        return *this;
    }

    Point operator++(int)
    {
        Point old = *this;
        ++(*this);
        return old;
    }

    Point& operator--()
    {
        --x;
        --y;
        return *this;
    }

    Point operator--(int)
    {
        Point old = *this;
        --(*this);
        return old;
    }

    void show() const { std::cout << '(' << x << ", " << y << ')'; }

private:
    int x, y;
};

void show(const char* expression, const Point& result, const Point& current)
{
    std::cout << expression << " 返回 ";
    result.show();
    std::cout << "，当前 ";
    current.show();
    std::cout << '\n';
}

int main()
{
    Point p(3, 5);
    show("++p", ++p, p);
    show("p++", p++, p);
    show("--p", --p, p);
    show("p--", p--, p);
}
