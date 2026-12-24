#include "person.h"
#include <iomanip>

Date::Date(int y, int m, int d) : year(y), month(m), day(d) {}

bool Date::valid() const
{
    const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 1 || year > 9999 || month < 1 || month > 12)
        return false;
    bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    int maxDay = lengths[month - 1] + (month == 2 && leap ? 1 : 0);
    return day >= 1 && day <= maxDay;
}

void Date::show(std::ostream& out) const
{
    const char fill = out.fill('0');
    out << std::setw(4) << year << '-'
        << std::setw(2) << month << '-' << std::setw(2) << day;
    out.fill(fill);
}

Person::Person() : number(0), sex('?'), birthday(), idNumber() {}

Person::Person(const Person& other)
    : number(other.number), sex(other.sex),
      birthday(other.birthday), idNumber(other.idNumber) {}

Person::~Person() = default;

bool Person::read(std::istream& in)
{
    int newNumber, y, m, d;
    char newSex;
    std::string id;
    if (!(in >> newNumber >> newSex >> y >> m >> d >> id) || newNumber <= 0)
        return false;
    Date date(y, m, d);
    if (!date.valid())
        return false;
    number = newNumber;
    sex = newSex;
    birthday = date;
    idNumber = id;
    return true;
}

void Person::show(std::ostream& out) const
{
    out << "编号 " << getNumber() << "，性别 " << sex << "，出生日期 ";
    birthday.show(out);
    out << "，证件号 " << idNumber << '\n';
}
