#ifndef PERSON_H
#define PERSON_H

#include <iostream>
#include <string>

class Date
{
public:
    Date(int year = 2000, int month = 1, int day = 1);
    bool valid() const;
    void show(std::ostream& out) const;

private:
    int year, month, day;
};

class Person
{
public:
    Person();
    Person(const Person& other);
    ~Person();

    bool read(std::istream& in = std::cin);
    void show(std::ostream& out = std::cout) const;
    inline int getNumber() const { return number; }

private:
    int number;
    char sex;
    Date birthday;  // 日期对象由 Person 直接持有。
    std::string idNumber;
};
#endif
