#include <iomanip>
#include <iostream>
#include <stdexcept>

class Shape
{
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

    double getArea() const { return width * height; }

private:
    double width, height;
};

class Square : public Rectangle
{
public:
    explicit Square(double side) : Rectangle(side, side) {}
};

class Circle : public Shape
{
public:
    explicit Circle(double radius) : radius(dimension(radius)) {}
    double getArea() const { return 3.141592653589793 * radius * radius; }

private:
    double radius;
};

int main()
{
    Rectangle rectangle(3, 4);
    Circle circle(2);
    Square square(5);
    std::cout << std::fixed << std::setprecision(4)
              << rectangle.getArea() << '\n'
              << circle.getArea() << '\n'
              << square.getArea() << '\n';
}
