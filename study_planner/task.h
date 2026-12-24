#ifndef TASK_H
#define TASK_H

#include <string>
#include <vector>

// Date 只保存有效日期。解析失败时会保留原来的值。
class Date
{
public:
    Date();
    static Date today();
    static bool parse(const std::string& text, Date& result);
    std::string text() const;
    int dayNumber() const;

private:
    Date(int year, int month, int day);
    static bool leapYear(int year);
    static int monthLength(int year, int month);
    int year_;
    int month_;
    int day_;
};

struct Task
{
    int id = 0;
    std::string course;
    std::string title;
    Date due;
    int minutes = 30;
    int importance = 3;
    bool done = false;
    int before = 0;       // 0 表示无前置，其余值为另一项任务的编号。
};

constexpr int MAX_TASK_MINUTES = 10080;
constexpr int MAX_BUDGET = 1440;
constexpr int MAX_TASKS = 500;

std::string trim(const std::string& text);
bool parseNumber(const std::string& text, int low, int high, int& result);
bool writeFile(const std::string& path, const std::string& content, std::string& error);

// 菜单拿到的是任务库的只读视图。所有修改都经过这里的校验。
class TaskBook
{
public:
    const std::vector<Task>& tasks() const;
    const Task* find(int id) const;
    bool add(Task& task, std::string& error);
    bool edit(const Task& task, std::string& error);
    bool erase(int id, std::string& error);
    bool load(const std::string& path, std::string& error);
    bool save(const std::string& path, std::string& error) const;

private:
    int indexOf(int id) const;
    bool validate(std::string& error) const;

    std::vector<Task> items_;
    int nextId_ = 1;
};

std::string taskLabel(const Task& task);

#endif
