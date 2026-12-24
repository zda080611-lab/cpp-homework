#ifndef STUDY_DISPLAY_H
#define STUDY_DISPLAY_H

#include "planner.h"
#include <iomanip>
#include <iostream>
#include <sstream>

// 以下函数只负责把数据转成可读的文字。计划预览和保存共用同一份输出。
inline std::string dueLabel(int days)
{
    if (days < 0)
        return "已逾期 " + std::to_string(-days) + " 天";
    if (days == 0)
        return "今天截止";
    if (days == 1)
        return "明天截止";
    return "还剩 " + std::to_string(days) + " 天";
}

inline std::string taskName(const Task& task)
{
    return "#" + std::to_string(task.id) + " [" + task.course + "] " + task.title;
}

inline void printTask(const Task& task, const Date& date)
{
    std::cout << taskName(task) << "  ";
    if (task.done)
        std::cout << "已完成";
    else
        std::cout << dueLabel(daysLeft(task, date))
                  << "  优先分 " << priorityScore(task, date);

    std::cout << "\n    截止 " << task.due.str()
              << "  预计 " << task.minutes << " 分钟"
              << "  重要度 " << task.importance << "/5";
    if (task.prerequisite)
        std::cout << "  前置 #" << task.prerequisite;
    std::cout << '\n';
}

inline void showList(const TaskList& tasks, const Date& date)
{
    if (tasks.empty())
    {
        std::cout << "没有符合条件的任务。\n";
        return;
    }

    long long minutes = 0;
    int pending = 0;
    for (const Task* task : tasks)
    {
        printTask(*task, date);
        if (!task->done)
        {
            minutes += task->minutes;
            ++pending;
        }
    }
    std::cout << "共 " << tasks.size() << " 项，未完成 " << pending
              << " 项，还需 " << minutes << " 分钟。\n";
}

// 各课程和全部任务使用同一套统计规则。
struct Statistics
{
    int total = 0;
    int finished = 0;
    int overdue = 0;
    int dueToday = 0;
    long long minutes = 0;

    void count(const Task& task, const Date& date)
    {
        ++total;
        if (task.done)
        {
            ++finished;
            return;
        }

        minutes += task.minutes;
        int days = daysLeft(task, date);
        if (days < 0)
            ++overdue;
        if (days == 0)
            ++dueToday;
    }

    double completionRate() const
    {
        if (total == 0)
            return 0;
        return 100.0 * finished / total;
    }
};

inline void printStats(const std::string& name, const Statistics& stats)
{
    std::cout << name << "  完成 " << stats.finished << "/" << stats.total
              << " (" << std::fixed << std::setprecision(1) << stats.completionRate()
              << "%)  逾期 " << stats.overdue << " 项  今日到期 " << stats.dueToday
              << " 项  剩余 " << stats.minutes << " 分钟\n";
}

inline void showStatistics(const TaskBook& book, const Date& date)
{
    if (book.all().empty())
    {
        std::cout << "任务库为空，添加任务后即可统计。\n";
        return;
    }

    Statistics overall;
    std::map<std::string, Statistics> byCourse;
    for (const Task& task : book.all())
    {
        overall.count(task, date);
        byCourse[task.course].count(task, date);
    }

    std::cout << "\n进度统计  " << date.str() << "\n";
    printStats("全部课程", overall);
    for (const auto& item : byCourse)
        printStats(item.first, item.second);

    std::cout << "逾期和今日到期只统计未完成任务。\n";
}

// 把排序依据展示出来，方便核对同一天截止的任务为什么有不同的次序。
inline void showScores(const TaskBook& book, const Date& date)
{
    std::cout << "\n优先分 = 紧迫分 + 重要度 × 10\n"
              << "已逾期 100，今天 80，明天 60，剩 2-3 天 40，"
              << "剩 4-7 天 20，超过 7 天 0。\n"
              << "同分先看截止日，再选耗时短的，最后按编号从小到大排列。\n"
              << "实际安排还要考虑前置条件和剩余时间。\n\n";

    TaskList pending = pendingByPriority(book.all(), date);
    if (pending.empty())
    {
        std::cout << "没有待评分的未完成任务。\n";
        return;
    }
    for (const Task* task : pending)
    {
        int days = daysLeft(*task, date);
        std::cout << taskName(*task) << "  " << dueLabel(days)
                  << "，" << task->minutes << " 分钟\n"
                  << "    " << urgencyPoints(days) << " + " << task->importance
                  << " × 10 = " << priorityScore(*task, date) << " 分";
        int parent = task->prerequisite;
        if (parent && !book.find(parent)->done)
            std::cout << "，须先完成 #" << parent;
        std::cout << '\n';
    }
}

inline std::string skipReason(const Task& task, const std::set<int>& ready,
                              int budget, int remaining)
{
    if (task.minutes > budget)
        return "单项用时超过全天可用时间";
    if (task.prerequisite && !ready.count(task.prerequisite))
        return "前置任务 #" + std::to_string(task.prerequisite) + " 未完成且未排入清单";
    return "剩余 " + std::to_string(remaining) + " 分钟，时间不足";
}

inline void writeSchedule(std::ostream& out, const TaskBook& book, const Date& date,
                          const Plan& plan)
{
    if (plan.ids.empty())
        out << "没有可排入的任务。\n";

    int number = 0;
    int elapsed = 0;
    for (int id : plan.ids)
    {
        const Task& task = *book.find(id);
        ++number;
        elapsed += task.minutes;
        out << number << ". " << taskName(task)
            << "  " << task.minutes << " 分钟，累计 " << elapsed << " 分钟\n";
        out << "   截止 " << task.due.str() << "（" << dueLabel(daysLeft(task, date))
            << "），重要度 " << task.importance << "/5，优先分 " << priorityScore(task, date);
        if (task.prerequisite)
            out << "，前置 #" << task.prerequisite;
        out << '\n';
    }
}

inline void writeSkipped(std::ostream& out, const TaskBook& book, const Date& date,
                         int budget, const Plan& plan)
{
    std::set<int> ready = completedIds(book.all());
    ready.insert(plan.ids.begin(), plan.ids.end());
    int remaining = budget - plan.minutes;

    out << "\n未安排的任务及原因\n";
    if (ready.size() == book.all().size())
    {
        out << "无。\n";
        return;
    }

    for (const Task* task : pendingByPriority(book.all(), date))
    {
        if (ready.count(task->id))
            continue;
        out << taskName(*task) << "（" << task->minutes << " 分钟）"
            << skipReason(*task, ready, budget, remaining) << "。\n";
    }
}

inline void writePlan(std::ostream& out, const std::string& method, const TaskBook& book,
                      const Date& date, int budget, const Plan& plan)
{
    out << "\n【" << method << "】\n";
    out << "安排 " << plan.ids.size() << " 项，用时 " << plan.minutes
        << "/" << budget << " 分钟，余 " << budget - plan.minutes
        << " 分钟，总分 " << plan.score << "。\n";
    writeSchedule(out, book, date, plan);
    writeSkipped(out, book, date, budget, plan);
    out << "核对通过。用时未超限，前置顺序正确，无已完成项或重复项。\n";
}

inline void writeComparison(std::ostream& out, const Plan& greedy, const Plan& best)
{
    out << "\n【两种方案对比】\n";
    out << "优先级法选了 " << greedy.ids.size() << " 项，共 " << greedy.minutes
        << " 分钟，" << greedy.score << " 分。\n";
    out << "背包法选了 " << best.ids.size() << " 项，共 " << best.minutes
        << " 分钟，" << best.score << " 分。\n";
    if (best.score == greedy.score)
        out << "两个方案的总分相同。\n";
    else
        out << "背包法总分高 " << best.score - greedy.score << " 分。\n";

    std::set<int> chosen(best.ids.begin(), best.ids.end());
    out << "仅优先级法选中";
    bool any = false;
    for (int id : greedy.ids)
    {
        if (!chosen.count(id))
        {
            out << " #" << id;
            any = true;
        }
        chosen.erase(id);
    }
    if (!any)
        out << "  无";
    out << "\n仅背包法选中";
    for (int id : chosen)
        out << " #" << id;
    if (chosen.empty())
        out << "  无";
    out << '\n';
}

// method 为 1 时仅生成优先级方案，为 2 时仅生成背包方案，为 3 时对比。
inline bool createReport(const TaskBook& book, const Date& date, int budget, int method,
                         std::string& report, std::string& error)
{
    report.clear();
    error.clear();
    if (!date.valid() || budget < 0 || budget > 1440)
    {
        error = "请指定有效日期和 0 至 1440 分钟的可用时间。";
        return false;
    }
    if (method < 1 || method > 3)
    {
        error = "请选择优先级法、背包法或两种方案对比。";
        return false;
    }
    std::ostringstream out;
    out << "学习清单  " << date.str() << "  可用 " << budget << " 分钟\n";
    out << "共 " << book.all().size() << " 项，已完成 " << completedIds(book.all()).size()
        << " 项。生成清单不会修改完成状态。\n";

    Plan greedy, best;
    if (method != 2)
    {
        greedy = makeGreedyPlan(book.all(), date, budget);
        if (!checkPlan(book, greedy, date, budget, error))
            return false;
        writePlan(out, "优先级法", book, date, budget, greedy);
    }
    if (method != 1)
    {
        if (!canUseKnapsack(book.all()))
        {
            error = "背包法最多支持 " + std::to_string(MAX_DP_TASKS)
                  + " 项未完成任务，请单独使用优先级法。";
            return false;
        }
        best = makeBestPlan(book.all(), date, budget);
        if (!checkPlan(book, best, date, budget, error))
            return false;
        writePlan(out, "背包法", book, date, budget, best);
    }
    if (method == 3)
        writeComparison(out, greedy, best);

    report = out.str();
    return true;
}

#endif
