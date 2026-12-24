#include <iomanip>
#include <iostream>
#include <stdexcept>

class Shape
{
public:
    virtual ~Shape() = default;
    virtual double getArea() const = 0;
    virtual double getPerim() const = 0;

protected:
    static double dimension(double value)
    {
        if (value < 0)
            throw std::invalid_argument("尺寸不能为负数");
        return value;
    }
};

class Rectangle : public Shape
{
public:
    Rectangle(double width, double height)
        : width(dimension(width)), height(dimension(height)) {}
    double getArea() const override { return width * height; }
    double getPerim() const override { return 2 * (width + height); }

private:
    double width, height;
};

class Circle : public Shape
{
public:
    explicit Circle(double radius) : radius(dimension(radius)) {}
    double getArea() const override { return pi * radius * radius; }
    double getPerim() const override { return 2 * pi * radius; }

private:
    static constexpr double pi = 3.141592653589793;
    double radius;
};

void show(const Shape& shape)
{
    std::cout << "面积 " << shape.getArea() << "，周长 " << shape.getPerim() << '\n';
}

int main()
{
    Rectangle rectangle(3, 4);
    Circle circle(2);
    std::cout << std::fixed << std::setprecision(4);
    show(rectangle);
    show(circle);
}
