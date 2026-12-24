#include <iomanip>
#include <iostream>
#include <stdexcept>

class SimpleCircle
{
public:
    explicit SimpleCircle(int radius = 0)
        : itsRadius(new int(validRadius(radius))) {}

    SimpleCircle(const SimpleCircle& other)
        : SimpleCircle(other.getRadius()) {}

    SimpleCircle& operator=(const SimpleCircle& other)
    {
        // 两个圆各自持有自己的 int，仅复制其中保存的值。
        if (this != &other)
            *itsRadius = *other.itsRadius;
        return *this;
    }

    ~SimpleCircle() { delete itsRadius; }

    int getRadius() const { return *itsRadius; }
    void setRadius(int radius) { *itsRadius = validRadius(radius); }

    double getArea() const
    {
        const double r = getRadius();
        return 3.141592653589793 * r * r;
    }

private:
    static int validRadius(int radius)
    {
        if (radius < 0)
            throw std::invalid_argument("半径不能为负数");
        return radius;
    }

    int* itsRadius;
};

int main()
{
    SimpleCircle a(3);
    SimpleCircle b(a);
    b.setRadius(5);
    SimpleCircle c;
    c = b;
    c.setRadius(7);
    std::cout << "a=" << a.getRadius() << " b=" << b.getRadius()
              << " c=" << c.getRadius() << '\n';
    std::cout << std::fixed << std::setprecision(4) << a.getArea() << '\n';
}
