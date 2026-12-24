#include "data_type.h"

DataType::DataType(char value) : kind(Kind::Character) { data.character = value; }
DataType::DataType(int value) : kind(Kind::Integer) { data.integer = value; }
DataType::DataType(double value) : kind(Kind::Real) { data.real = value; }

void DataType::show(std::ostream& out) const
{
    // 只读取与构造时类型相同的联合体成员。
    switch (kind)
    {
    case Kind::Character: out << data.character; break;
    case Kind::Integer: out << data.integer; break;
    case Kind::Real: out << data.real; break;
    }
    out << '\n';
}
