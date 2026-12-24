// 作业 01  学习任务安排系统
// 编译：g++ -std=c++17 main.cpp -o planner
// 运行：./planner             演示：./planner --demo
#include "display.h"
#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

using namespace std;

// 统一用 getline 读取整行，避免输入数字后残留的换行符影响下一次读入。
struct CancelInput {};
struct EndOfInput {};

string readLine(const string& prompt)
{
    cout << prompt << " > ";
    string line;
    if (!getline(cin, line))
        throw EndOfInput();

    line = trim(line);
    if (line == ":q")
        throw CancelInput();
    return line;
}

string askText(const string& prompt, const string& old = "")
{
    string label = prompt;
    if (!old.empty())
        label += " [" + old + "]";

    while (true)
    {
        string text = readLine(label);
        if (text.empty() && !old.empty())
            return old;
        if (text.empty())
            cout << "此项不能为空，请重新输入。\n";
        else if (text.find('\t') != string::npos)
            cout << "名称中不能有制表符，请改用空格。\n";
        else
            return text;
    }
}

// 菜单中的整数都是非负数，用 -1 表示没有默认值。
int askNumber(const string& prompt, int low, int high, int fallback = -1)
{
    string label = prompt;
    if (fallback >= 0)
        label += " [" + to_string(fallback) + "]";

    while (true)
    {
        string text = readLine(label);
        if (text.empty() && fallback >= 0)
            return fallback;

        int result;
        if (parseInt(text, low, high, result))
            return result;
        cout << "请输入 " << low << " 到 " << high << " 之间的整数。\n";
    }
}

Date askDate(const string& prompt, const Date& fallback)
{
    string label = prompt + " YYYY-MM-DD [" + fallback.str() + "]";
    while (true)
    {
        string text = readLine(label);
        if (text.empty())
            return fallback;
        Date result;
        if (parseDate(text, result))
            return result;
        cout << "日期无效，请检查年月日。例如 2028-02-29。\n";
    }
}

bool confirm(const string& question)
{
    while (true)
    {
        string answer = readLine(question + " (y/N)");
        if (answer == "y" || answer == "Y")
            return true;
        if (answer.empty() || answer == "n" || answer == "N")
            return false;
        cout << "输入 y 确认，输入 n 或按回车取消。\n";
    }
}

class Application
{
    TaskBook book;
    bool demo;
    Date date;
    string dataFile;

    string planFile() const
    {
        string prefix = demo ? "demo_plan_" : "plan_";
        return prefix + date.str() + ".txt";
    }

    // 使用副本编辑，只有文件写入成功才更新当前任务库。
    bool commit(TaskBook& next)
    {
        string error;
        if (!next.save(dataFile, error))
        {
            cout << "保存失败，本次修改未生效。" << error << '\n';
            return false;
        }
        book = std::move(next);
        cout << "已保存到 " << dataFile << "。\n";
        return true;
    }

    // 任务编号在删除或排序后仍保持不变，所以不能用编号直接作为数组下标。
    Task chooseTask() const
    {
        if (book.all().empty())
        {
            cout << "任务库为空，请先添加任务。\n";
            throw CancelInput();
        }

        for (const Task& item : book.all())
            cout << taskName(item) << (item.done ? "  已完成" : "  未完成") << '\n';

        while (true)
        {
            int id = askNumber("选择任务编号，0 返回", 0, INT_MAX);
            if (id == 0)
                throw CancelInput();
            const Task* item = book.find(id);
            if (item)
                return *item;
            cout << "找不到这个编号，请重新输入。\n";
        }
    }

    int askPrerequisite(const Task& item) const
    {
        if (book.all().empty())
            return 0;
        while (true)
        {
            int id = askNumber("前置任务编号，0 表示无", 0, INT_MAX, item.prerequisite);
            if (id == 0)
                return 0;
            if (id == item.id)
                cout << "任务不能依赖自己。\n";
            else if (book.find(id) == nullptr)
                cout << "该前置任务不存在。\n";
            else
                return id;
        }
    }

    void inputTask(Task& item) const
    {
        cout << "直接回车使用方括号内的值，输入 :q 取消。\n";
        item.course = askText("所属课程", item.course);
        item.title = askText("任务名称", item.title);
        item.due = askDate("截止日期", item.id == 0 ? date : item.due);
        item.minutes = askNumber("预计分钟数 (1-10080)", 1, 10080,
                                 item.id == 0 ? -1 : item.minutes);
        item.importance = askNumber("重要度 (1-5，5 最高)", 1, 5,
                                    item.id == 0 ? 3 : item.importance);
        item.prerequisite = askPrerequisite(item);
        item.done = askNumber("状态 (0 未完成，1 已完成)", 0, 1, item.done ? 1 : 0) == 1;
    }

    void addTask()
    {
        Task item;
        inputTask(item);

        TaskBook next = book;
        string error;
        if (!next.add(item, error))
        {
            cout << "未添加。" << error << '\n';
            return;
        }
        if (commit(next))
            printTask(item, date);
    }

    void updateTask(bool onlyStatus)
    {
        Task item = chooseTask();
        printTask(item, date);
        if (onlyStatus)
        {
            string question = item.done ? "撤销完成状态？" : "标记为已完成？";
            if (!confirm(question))
                return;
            item.done = !item.done;
        }
        else
        {
            inputTask(item);
        }

        TaskBook next = book;
        string error;
        if (!next.update(item, error))
        {
            cout << "未修改。" << error << '\n';
            return;
        }
        if (commit(next))
            printTask(item, date);
    }

    void deleteTask()
    {
        Task item = chooseTask();
        printTask(item, date);
        if (!confirm("确定删除此任务？"))
            return;

        TaskBook next = book;
        string error;
        if (!next.remove(item.id, error))
        {
            cout << "未删除。" << error << '\n';
            return;
        }
        if (commit(next))
            cout << "已删除 " << taskName(item) << "。\n";
    }

    void showAll() const
    {
        TaskList tasks;
        for (const Task& item : book.all())
            tasks.push_back(&item);
        showList(tasks, date);
    }

    void search() const
    {
        cout << "1 未完成   2 已逾期   3 今日到期   4 未来七天到期\n"
             << "5 已完成   6 课程或名称关键词   7 按编号查询   0 返回\n";
        int option = askNumber("请选择", 0, 7);
        if (option == 0)
            return;

        TaskList result;
        if (option <= 4)
        {
            // 逾期、今日到期和未来七天到期都只看未完成的任务。
            for (const Task* task : pendingByPriority(book.all(), date))
            {
                int days = daysLeft(*task, date);
                if (option == 1 || (option == 2 && days < 0)
                    || (option == 3 && days == 0)
                    || (option == 4 && days >= 1 && days <= 7))
                    result.push_back(task);
            }
        }
        else if (option == 7)
        {
            int id = askNumber("任务编号", 1, INT_MAX);
            const Task* task = book.find(id);
            if (task)
                result.push_back(task);
        }
        else
        {
            string word;
            if (option == 6)
                word = askText("关键词");
            for (const Task& task : book.all())
            {
                bool matches = task.title.find(word) != string::npos
                            || task.course.find(word) != string::npos;
                if ((option == 5 && task.done) || (option == 6 && matches))
                    result.push_back(&task);
            }
        }
        showList(result, date);
    }

    void generatePlan() const
    {
        int budget = askNumber("当天可用的分钟数 (0-1440)", 0, 1440);
        cout << "1 优先级法，先安排当前能做的高分任务\n"
             << "2 背包法，使清单的总分尽可能高\n"
             << "3 同时生成两份清单并比较\n";
        int method = askNumber("安排方式 (1-3)", 1, 3, 1);

        string report;
        string error;
        if (!createReport(book, date, budget, method, report, error))
        {
            cout << "无法生成清单。" << error << '\n';
            return;
        }
        cout << '\n' << report;
        string file = planFile();
        if (filesystem::exists(file) && !confirm("该日期已有清单，覆盖原文件？"))
        {
            cout << "保留原清单，本次仅预览。\n";
            return;
        }
        if (!saveText(file, report, error))
            cout << "清单未保存。" << error << '\n';
        else
            cout << "清单已保存到 " << file << "。\n";
    }

    void readPlan() const
    {
        string file = planFile();
        ifstream input(file);
        if (!input)
        {
            cout << "无法打开 " << file << "，请确认已生成该日清单且文件可读。\n";
            return;
        }
        cout << "以下是保存时的清单，任务变动后请重新生成。\n";
        string line;
        while (getline(input, line))
            cout << line << '\n';
        if (input.bad())
            cout << "清单没有读完，请检查文件。\n";
    }

    void changeDate()
    {
        cout << "当前日期用于查询、统计和生成清单。只在本次运行中有效。\n";
        Date original = demo ? Date{2026, 12, 16} : today();
        date = askDate("设置日期，回车恢复默认", original);
        cout << "已切换到 " << date.str() << "。\n";
    }

    void showMenu() const
    {
        cout << "\n========== 学习任务安排系统 ==========";
        if (demo)
            cout << "  [演示]";
        cout << "\n日期 " << date.str() << "    任务 " << book.all().size() << " 项\n"
             << " 1  全部任务          2  添加任务\n"
             << " 3  修改任务          4  删除任务\n"
             << " 5  完成或撤销        6  查询与筛选\n"
             << " 7  生成学习清单      8  查看已存清单\n"
             << " 9  进度统计         10  切换日期\n"
             << "11  优先分明细        0  退出\n";
    }

public:
    explicit Application(bool useDemo)
    {
        demo = useDemo;
        date = demo ? Date{2026, 12, 16} : today();
        dataFile = demo ? "demo_tasks.tsv" : "tasks.tsv";
    }

    bool start()
    {
        // 演示数据只在第一次演示时复制，后面的操作不改变原始样例。
        string error;
        if (demo && !filesystem::exists(dataFile))
        {
            string sample = "tests/sample.tsv";
            if (!filesystem::is_regular_file(sample))
            {
                cerr << "找不到 " << sample << "，请在工程目录运行。\n";
                return false;
            }
            if (!book.load(sample, error) || !book.save(dataFile, error))
            {
                cerr << "演示数据初始化失败。" << error << '\n';
                return false;
            }
        }
        else if (!book.load(dataFile, error))
        {
            cerr << "无法加载 " << dataFile << "。" << error
                 << "\n原文件未改动，请先检查数据。\n";
            return false;
        }

        cout << "任务文件 " << dataFile << "，共 " << book.all().size() << " 项。\n";
        if (demo)
            cout << "演示模式与个人数据分开保存。可先选 7，输入 90，再选 3。\n";
        else if (book.all().empty())
            cout << "可以用 2 添加首项任务，或用 --demo 参数体验样例。\n";
        cout << "任务改动自动保存。输入 :q 可取消当前操作。\n";
        return true;
    }

    void run()
    {
        while (true)
        {
            try
            {
                showMenu();
                int choice = askNumber("请选择", 0, 11);
                cout << '\n';
                switch (choice)
                {
                    case 1:  showAll();          break;
                    case 2:  addTask();          break;
                    case 3:  updateTask(false);  break;
                    case 4:  deleteTask();       break;
                    case 5:  updateTask(true);   break;
                    case 6:  search();           break;
                    case 7:  generatePlan();     break;
                    case 8:  readPlan();         break;
                    case 9:  showStatistics(book, date); break;
                    case 10: changeDate();       break;
                    case 11: showScores(book, date); break;
                    case 0:  return;
                }
            }
            catch (const CancelInput&)
            {
                cout << "已返回主菜单。\n";
            }
            catch (const EndOfInput&)
            {
                cout << "\n输入结束。\n";
                return;
            }
        }
    }
};

int main(int argc, char* argv[])
{
    string option = argc > 1 ? argv[1] : "";
    if (argc > 2 || (argc == 2 && option != "--demo"))
    {
        cout << "用法 " << argv[0] << " [--demo]\n"
             << "不带参数管理个人任务，--demo 使用独立演示数据。\n";
        return argc == 2 && option == "--help" ? 0 : 1;
    }

    try
    {
        Application app(option == "--demo");
        if (!app.start())
            return 1;
        app.run();
        cout << "已退出学习任务安排系统。\n";
    }
    catch (const exception& error)
    {
        cerr << "运行出错。" << error.what() << '\n';
        return 1;
    }
    return 0;
}
