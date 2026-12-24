#include "console.h"
#include "strategy.h"

#include <iomanip>
#include <iostream>
#include <map>

using namespace std;

string askLine(const string& prompt)
{
    cout << prompt << " > ";
    string line;
    if (!getline(cin, line))
        throw EndInput{};
    line = trim(line);
    if (line == ":q")
        throw CancelInput{};
    return line;
}

string askText(const string& prompt, const string& old)
{
    string label = old.empty() ? prompt : prompt + " [" + old + "]";
    while (true)
    {
        string value = askLine(label);
        if (value.empty() && !old.empty())
            return old;
        if (value.empty())
            cout << "内容不能为空。\n";
        else if (value.find('\t') != string::npos)
            cout << "请用空格分隔文字。\n";
        else
            return value;
    }
}

int askInt(const string& prompt, int low, int high, int old)
{
    string label = prompt + " (" + to_string(low) + " 至 " + to_string(high) + ")";
    if (old >= 0)
        label += " [" + to_string(old) + "]";
    while (true)
    {
        string value = askLine(label);
        if (value.empty() && old >= 0)
            return old;
        int result;
        if (parseNumber(value, low, high, result))
            return result;
        cout << "请输入 " << low << " 到 " << high << " 的整数。\n";
    }
}

Date askDate(const string& prompt, const Date& old)
{
    string label = prompt + " YYYY-MM-DD [" + old.text() + "]";
    while (true)
    {
        string value = askLine(label);
        if (value.empty())
            return old;
        Date result;
        if (Date::parse(value, result))
            return result;
        cout << "日期无效，请检查年月日。\n";
    }
}

bool confirm(const string& prompt)
{
    while (true)
    {
        string value = askLine(prompt + " (y/N)");
        if (value == "y" || value == "Y")
            return true;
        if (value.empty() || value == "n" || value == "N")
            return false;
        cout << "请输入 y 或 n。\n";
    }
}

void printTask(const Task& item, const Date& date)
{
    cout << taskLabel(item) << "  "
         << (item.done ? "已完成" : dueStatus(daysLeft(item, date))) << '\n'
         << "    截止 " << item.due.text() << "，用时 " << item.minutes
         << " 分钟，重要度 " << item.importance << "/5";
    if (item.before != 0)
        cout << "，前置 #" << item.before;
    cout << '\n';
}

namespace
{
    struct Counts
    {
        int total = 0;
        int done = 0;
        int overdue = 0;
        int today = 0;
        int minutes = 0;

        void count(const Task& item, const Date& date)
        {
            ++total;
            if (item.done)
            {
                ++done;
                return;
            }
            minutes += item.minutes;
            int days = daysLeft(item, date);
            if (days < 0)
                ++overdue;
            if (days == 0)
                ++today;
        }

        void print(const string& label) const
        {
            double percentage = total == 0 ? 0 : 100.0 * done / total;
            cout << label << "  完成 " << done << "/" << total << " ("
                 << fixed << setprecision(1) << percentage << "%)"
                 << "，逾期 " << overdue << " 项，今日截止 " << today
                 << " 项，待办 " << minutes << " 分钟\n";
        }
    };
}

void printTotals(const TaskBook& book, const Date& date)
{
    Counts all;
    map<string, Counts> courses;
    for (const Task& item : book.tasks())
    {
        all.count(item, date);
        courses[item.course].count(item, date);
    }

    all.print("全部课程");
    for (const auto& pair : courses)
        pair.second.print(pair.first);
}

void printRanking(const TaskBook& book, const Date& date)
{
    cout << "优先分 = 紧迫分 + 8 × 重要度\n"
         << "逾期 60，今天 45，明天 30，2–3 天 18，4–7 天 8，更远 0。\n"
         << "同分依次按截止日、预计用时和编号升序。\n";

    vector<const Task*> pending = rankedTasks(book, date);
    if (pending.empty())
        cout << "没有未完成的任务。\n";
    for (const Task* item : pending)
    {
        int days = daysLeft(*item, date);
        cout << taskLabel(*item) << "  " << dueStatus(days) << "  "
             << urgency(days) << " + 8 × " << item->importance
             << " = " << taskScore(*item, date) << " 分，" << item->minutes << " 分钟\n";
    }
}
