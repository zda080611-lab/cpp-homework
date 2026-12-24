#include "console.h"
#include "strategy.h"
#include "task.h"

#include <climits>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

using namespace std;

namespace
{
    Date initialDate(bool demo)
    {
        if (!demo)
            return Date::today();

        Date date;
        Date::parse("2026-12-16", date);
        return date;
    }

    string listName(bool demo, const Date& date)
    {
        return (demo ? "demo_plan_" : "plan_") + date.text() + ".txt";
    }

    void menu(bool demo, const Date& date, size_t count)
    {
        cout << "\n========== 学习任务安排系统 ==========";
        if (demo)
            cout << " [演示]";
        cout << "\n日期 " << date.text() << "   任务 " << count << " 项\n"
             << " 1 查看全部       2 新增任务       3 修改任务\n"
             << " 4 删除任务       5 完成或撤销     6 条件查询\n"
             << " 7 生成清单       8 读取旧清单     9 课程统计\n"
             << "10 切换日期      11 优先分明细     0 退出\n";
    }

    void printMatches(const vector<const Task*>& result, const Date& date)
    {
        if (result.empty())
        {
            cout << "没有符合条件的任务。\n";
            return;
        }

        int minutes = 0;
        for (const Task* item : result)
        {
            printTask(*item, date);
            if (!item->done)
                minutes += item->minutes;
        }
        cout << "共 " << result.size() << " 项，未完成部分需 " << minutes << " 分钟。\n";
    }

    void showFile(const string& path)
    {
        if (!filesystem::is_regular_file(path))
        {
            cout << "未找到 " << path << "。可切换日期后查看对应的旧清单。\n";
            return;
        }

        ifstream in(path, ios::binary);
        if (!in)
        {
            cout << "无法读取 " << path << "。\n";
            return;
        }
        cout << "以下为生成时的快照。任务修改后，请重新生成。\n\n";
        string line;
        while (getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            cout << line << '\n';
        }
        if (in.bad())
            cout << "读取中断。\n";
    }
}

class Application
{
public:
    explicit Application(bool demo)
        : demo_(demo), date_(initialDate(demo)), data_(demo ? "demo_tasks.tsv" : "tasks.tsv")
    {
    }

    bool open();
    void run();

private:
    Task chooseTask() const;
    void readFields(Task& task) const;
    bool persist(TaskBook& candidate);
    void add();
    void edit(bool changeStatus);
    void erase();
    void showAll() const;
    void query() const;
    void generate() const;
    void changeDate();

    bool demo_;
    Date date_;
    string data_;
    TaskBook book_;
};

bool Application::open()
{
    string error;
    if (demo_ && !filesystem::exists(data_))
    {
        const string sample = "tests/sample.tsv";
        if (!filesystem::is_regular_file(sample))
        {
            cerr << "缺少 " << sample << "。请把工作目录设在项目根目录。\n";
            return false;
        }

        if (!book_.load(sample, error) || !book_.save(data_, error))
        {
            cerr << "载入演示数据失败。" << error << '\n';
            return false;
        }
    }
    else if (!book_.load(data_, error))
    {
        cerr << "载入 " << data_ << " 失败。" << error << " 原文件已保留。\n";
        return false;
    }

    cout << "读取 " << data_ << "，共 " << book_.tasks().size() << " 项。\n"
         << "任务改动立即保存。输入 :q 取消本次操作。\n";
    if (demo_)
        cout << "演示可先选 7，输入 90，再选 3 比较两种方案。\n";
    if (!demo_ && book_.tasks().empty())
        cout << "个人任务库为空。选 2 可新增任务。\n";
    return true;
}

Task Application::chooseTask() const
{
    if (book_.tasks().empty())
    {
        cout << "任务库为空。\n";
        throw CancelInput{};
    }

    for (const Task& item : book_.tasks())
        cout << taskLabel(item) << (item.done ? "（已完成）" : "") << '\n';

    while (true)
    {
        int id = askInt("任务编号，0 返回", 0, INT_MAX);
        if (id == 0)
            throw CancelInput{};

        const Task* item = book_.find(id);
        if (item)
            return *item;
        cout << "找不到该编号。\n";
    }
}

void Application::readFields(Task& item) const
{
    cout << "方括号内为默认值。可输入 :q 取消。\n";
    item.course = askText("所属课程", item.course);
    item.title = askText("任务名称", item.title);
    item.due = askDate("截止日期", item.id == 0 ? date_ : item.due);
    item.minutes = askInt("预计用时（分钟）", 1, MAX_TASK_MINUTES, item.minutes);
    item.importance = askInt("重要度", 1, 5, item.importance);

    if (!book_.tasks().empty())
    {
        while (true)
        {
            int id = askInt("前置任务编号，0 表示无", 0, INT_MAX, item.before);
            if (id == 0 || (id != item.id && book_.find(id)))
            {
                item.before = id;
                break;
            }
            cout << "该编号不存在，或选中了任务自身。\n";
        }
    }
    item.done = askInt("完成状态，0 未完成，1 已完成", 0, 1, item.done ? 1 : 0) == 1;
}

bool Application::persist(TaskBook& candidate)
{
    string error;
    if (!candidate.save(data_, error))
    {
        cout << "未能保存修改。" << error << '\n';
        return false;
    }

    // 只有磁盘写入成功后，才让菜单看到新的任务库。
    book_ = std::move(candidate);
    cout << "已保存 " << data_ << "。\n";
    return true;
}

void Application::add()
{
    if (book_.tasks().size() >= MAX_TASKS)
    {
        cout << "任务库已满，上限 " << MAX_TASKS << " 项。\n";
        return;
    }

    Task item;
    readFields(item);
    TaskBook candidate = book_;
    string error;
    if (!candidate.add(item, error))
    {
        cout << "新增失败。" << error << '\n';
        return;
    }
    if (persist(candidate))
        printTask(item, date_);
}

void Application::edit(bool changeStatus)
{
    Task item = chooseTask();
    printTask(item, date_);
    if (changeStatus)
    {
        if (!confirm(item.done ? "确认撤销完成？" : "确认标记为完成？"))
            return;
        item.done = !item.done;
    }
    else
    {
        readFields(item);
    }

    TaskBook candidate = book_;
    string error;
    if (!candidate.edit(item, error))
    {
        cout << "修改失败。" << error << '\n';
        return;
    }
    if (persist(candidate))
        printTask(item, date_);
}

void Application::erase()
{
    Task item = chooseTask();
    printTask(item, date_);
    if (!confirm("确认删除这项任务？"))
        return;

    TaskBook candidate = book_;
    string error;
    if (!candidate.erase(item.id, error))
    {
        cout << "删除失败。" << error << '\n';
        return;
    }
    if (persist(candidate))
        cout << "已删除 " << taskLabel(item) << "。\n";
}

void Application::showAll() const
{
    vector<const Task*> result;
    for (const Task& item : book_.tasks())
        result.push_back(&item);
    printMatches(result, date_);
}

void Application::query() const
{
    cout << "1 未完成   2 已逾期   3 今日截止   4 未来七天\n"
         << "5 已完成   6 按课程或标题找关键词   7 按编号   0 返回\n";
    int type = askInt("查询方式", 0, 7);
    if (type == 0)
        return;

    vector<const Task*> result;
    if (type <= 4)
    {
        for (const Task* item : rankedTasks(book_, date_))
        {
            int days = daysLeft(*item, date_);
            if (type == 1 || (type == 2 && days < 0) || (type == 3 && days == 0)
                || (type == 4 && days > 0 && days <= 7))
                result.push_back(item);
        }
    }
    else if (type == 7)
    {
        int id = askInt("任务编号", 1, INT_MAX);
        const Task* item = book_.find(id);
        if (item)
            result.push_back(item);
    }
    else
    {
        string keyword;
        if (type == 6)
            keyword = askText("关键词");
        for (const Task& item : book_.tasks())
        {
            if (type == 5 && item.done)
                result.push_back(&item);
            if (type == 6 && (item.course.find(keyword) != string::npos
                           || item.title.find(keyword) != string::npos))
                result.push_back(&item);
        }
    }
    printMatches(result, date_);
}

void Application::generate() const
{
    int budget = askInt("当天可用时间（分钟）", 0, MAX_BUDGET);
    cout << "1 优先级法   2 背包法   3 两种方法对比\n";
    int method = askInt("安排方式", 1, 3, 1);

    PriorityStrategy priority;
    KnapsackStrategy knapsack;
    const Strategy* methods[] = {&priority, &knapsack};
    Plan plans[2];

    ostringstream output;
    output << date_.text() << " 学习清单，可用 " << budget << " 分钟\n"
           << "清单按执行顺序列出任务。实际做完后，用菜单 5 标为完成。\n";
    for (int i = 0; i < 2; ++i)
    {
        if (method != 3 && method != i + 1)
            continue;
        plans[i] = methods[i]->build(book_, date_, budget);
        if (!verifyPlan(book_, date_, budget, plans[i]))
        {
            cout << "清单校验失败，本次结果未保存。\n";
            return;
        }
        printPlan(output, book_, date_, budget, methods[i]->name(), plans[i]);
    }

    if (method == 3)
    {
        output << "\n对比结果：优先级法 " << plans[0].score
               << " 分，背包法 " << plans[1].score
               << " 分，差 " << plans[1].score - plans[0].score << " 分。\n";
        output << "优先级法安排 " << plans[0].order.size() << " 项，背包法安排 "
               << plans[1].order.size() << " 项。\n";
    }

    string report = output.str();
    cout << '\n' << report;
    string path = listName(demo_, date_);
    if (filesystem::exists(path) && !confirm("同一天已有清单。覆盖旧清单？"))
    {
        cout << "保留原清单。\n";
        return;
    }

    string error;
    if (writeFile(path, report, error))
        cout << "清单已保存到 " << path << "。\n";
    else
        cout << "清单保存失败。" << error << '\n';
}

void Application::changeDate()
{
    cout << "改动只影响本次启动的查询、统计和安排。\n";
    date_ = askDate("设置日期，回车恢复默认", initialDate(demo_));
    cout << "当前日期 " << date_.text() << "。\n";
}

void Application::run()
{
    while (true)
    {
        try
        {
            menu(demo_, date_, book_.tasks().size());
            int choice = askInt("请选择", 0, 11);
            cout << '\n';
            switch (choice)
            {
            case 0: return;
            case 1: showAll(); break;
            case 2: add(); break;
            case 3: edit(false); break;
            case 4: erase(); break;
            case 5: edit(true); break;
            case 6: query(); break;
            case 7: generate(); break;
            case 8: showFile(listName(demo_, date_)); break;
            case 9: printTotals(book_, date_); break;
            case 10: changeDate(); break;
            case 11: printRanking(book_, date_); break;
            }
        }
        catch (const CancelInput&)
        {
            cout << "已返回主菜单。\n";
        }
        catch (const EndInput&)
        {
            cout << "\n输入结束。\n";
            return;
        }
    }
}

int main(int argc, char* argv[])
{
    bool demo = (argc == 2 && string(argv[1]) == "--demo");
    if (argc != 1 && !demo)
    {
        cout << "用法 " << argv[0] << " [--demo]\n";
        return argc == 2 && string(argv[1]) == "--help" ? 0 : 1;
    }

    try
    {
        Application app(demo);
        if (!app.open())
            return 1;
        app.run();
        cout << "已退出学习任务安排系统。\n";
    }
    catch (const exception& error)
    {
        cerr << "运行错误。" << error.what() << '\n';
        return 1;
    }
    return 0;
}
