#include "person.h"

int main()
{
    // 键盘依次输入编号、性别、出生年、月、日和证件字符串。
    Person person;
    if (!person.read())
    {
        std::cerr << "人员信息无效\n";
        return 1;
    }
    Person copy(person);
    person.show();
    std::cout << "复制对象：";
    copy.show();
}
