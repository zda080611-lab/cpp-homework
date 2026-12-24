#ifndef CIRCLE_H
#define CIRCLE_H
class Circle
{
public:
    explicit Circle(double radius);
    double getArea() const;

private:
    double radius;
};
#endif
