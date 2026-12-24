#ifndef DATA_TYPE_H
#define DATA_TYPE_H
#include <ostream>

class DataType
{
public:
    explicit DataType(char value);
    explicit DataType(int value);
    explicit DataType(double value);
    void show(std::ostream& out) const;

private:
    enum class Kind { Character, Integer, Real };
    Kind kind;
    union Value
    {
        char character;
        int integer;
        double real;
    } data{};
};
#endif
