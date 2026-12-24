#include "strategy.h"

#include <algorithm>
#include <map>
#include <ostream>
#include <set>
#include <utility>

using namespace std;

int daysLeft(const Task& item, const Date& date)
{
    return item.due.dayNumber() - date.dayNumber();
}

int urgency(int days)
{
    if (days < 0)
        return 60;
    if (days == 0)
        return 45;
    if (days == 1)
        return 30;
    if (days <= 3)
        return 18;
    if (days <= 7)
        return 8;
    return 0;
}

int taskScore(const Task& item, const Date& date)
{
    return urgency(daysLeft(item, date)) + 8 * item.importance;
}

string dueStatus(int days)
{
    if (days < 0)
        return "逾期 " + to_string(-days) + " 天";
    if (days == 0)
        return "今日截止";
    if (days == 1)
        return "明日截止";
    return "距截止 " + to_string(days) + " 天";
}

namespace
{
    struct Candidate
    {
        const Task* task;
        int days;
        int score;
    };

    bool comesFirst(const Candidate& a, const Candidate& b)
    {
        if (a.score != b.score)
            return a.score > b.score;
        if (a.days != b.days)
            return a.days < b.days;
        if (a.task->minutes != b.task->minutes)
            return a.task->minutes < b.task->minutes;
        return a.task->id < b.task->id;
    }

    set<int> readyAtStart(const TaskBook& book)
    {
        set<int> ready{0};
        for (const Task& item : book.tasks())
        {
            if (item.done)
                ready.insert(item.id);
        }
        return ready;
    }

    void append(Plan& plan, const Task& item, int score)
    {
        plan.order.push_back(item.id);
        plan.minutes += item.minutes;
        plan.score += score;
    }

    struct Entry
    {
        const Task* task;
        size_t nextTree;  // 跳过当前任务及其所有后续任务时，下一个位置。
    };

    using Children = map<int, vector<const Task*>>;

    void flatten(const Task& item, const Children& children, vector<Entry>& order)
    {
        size_t current = order.size();
        order.push_back({&item, 0});
        auto found = children.find(item.id);
        if (found != children.end())
        {
            for (const Task* child : found->second)
                flatten(*child, children, order);
        }
        order[current].nextTree = order.size();
    }

    vector<Entry> prerequisiteOrder(const TaskBook& book, const Date& date)
    {
        Children children;
        set<int> ready = readyAtStart(book);
        for (const Task* item : rankedTasks(book, date))
        {
            // 前置已完成的任务相当于没有未完成的父节点。
            int parent = ready.count(item->before) ? 0 : item->before;
            children[parent].push_back(item);
        }

        vector<Entry> order;
        for (const Task* root : children[0])
            flatten(*root, children, order);
        return order;
    }

    string skippedReason(const Task& item, int budget, int left, const set<int>& ready)
    {
        if (item.minutes > budget)
            return "单项用时超过可用时间";
        if (!ready.count(item.before))
            return "前置 #" + to_string(item.before) + " 未完成且未安排";
        return "剩余 " + to_string(left) + " 分钟，无法放入";
    }
}

vector<const Task*> rankedTasks(const TaskBook& book, const Date& date)
{
    vector<Candidate> ranks;
    for (const Task& item : book.tasks())
    {
        if (!item.done)
            ranks.push_back({&item, daysLeft(item, date), taskScore(item, date)});
    }

    // 选择排序。每轮在未排序部分找到排名最高的一项，和第 i 项交换。
    for (size_t i = 0; i < ranks.size(); ++i)
    {
        size_t best = i;
        for (size_t j = i + 1; j < ranks.size(); ++j)
        {
            if (comesFirst(ranks[j], ranks[best]))
                best = j;
        }
        if (best != i)
            swap(ranks[i], ranks[best]);
    }

    vector<const Task*> result;
    for (const Candidate& row : ranks)
        result.push_back(row.task);
    return result;
}

const char* PriorityStrategy::name() const
{
    return "优先级法";
}

Plan PriorityStrategy::build(const TaskBook& book, const Date& date, int budget) const
{
    Plan plan;
    set<int> ready = readyAtStart(book);
    vector<const Task*> ranked = rankedTasks(book, date);

    while (plan.minutes < budget)
    {
        const Task* next = nullptr;
        for (const Task* item : ranked)
        {
            if (!ready.count(item->id) && ready.count(item->before)
                && item->minutes <= budget - plan.minutes)
            {
                next = item;
                break;
            }
        }
        if (!next)
            break;

        append(plan, *next, taskScore(*next, date));
        ready.insert(next->id);
        // 新排入的任务可能解锁更高分的任务，所以下一轮仍从表头选。
    }
    return plan;
}

const char* KnapsackStrategy::name() const
{
    return "背包法";
}

Plan KnapsackStrategy::build(const TaskBook& book, const Date& date, int budget) const
{
    vector<Entry> order = prerequisiteOrder(book, date);
    size_t width = static_cast<size_t>(budget) + 1;
    vector<vector<int>> best(order.size() + 1, vector<int>(width, 0));

    // best[i][t] 表示现在看到 i，剩 t 分钟，接下来可获得的最高总分。
    // 因为先看前置任务，走到 i 时，它尚未完成的前置都已经选入。
    for (size_t i = order.size(); i > 0;)
    {
        --i;
        const Task& item = *order[i].task;
        size_t cost = static_cast<size_t>(item.minutes);
        int score = taskScore(item, date);
        for (size_t t = 0; t < width; ++t)
        {
            int skip = best[order[i].nextTree][t];
            best[i][t] = skip;
            if (cost <= t)
                best[i][t] = max(skip, score + best[i + 1][t - cost]);
        }
    }

    Plan plan;
    size_t i = 0;
    size_t t = static_cast<size_t>(budget);
    while (i < order.size())
    {
        const Task& item = *order[i].task;
        size_t cost = static_cast<size_t>(item.minutes);
        int score = taskScore(item, date);
        if (cost <= t && best[i][t] == score + best[i + 1][t - cost])
        {
            append(plan, item, score);
            t -= cost;
            ++i;
        }
        else
        {
            i = order[i].nextTree;
        }
    }
    return plan;
}

bool verifyPlan(const TaskBook& book, const Date& date, int budget, const Plan& plan)
{
    set<int> ready = readyAtStart(book);
    int minutes = 0;
    int score = 0;
    for (int id : plan.order)
    {
        const Task* item = book.find(id);
        if (!item || ready.count(id) || !ready.count(item->before))
            return false;
        minutes += item->minutes;
        if (minutes > budget)
            return false;
        score += taskScore(*item, date);
        ready.insert(id);
    }
    return minutes == plan.minutes && score == plan.score;
}

void printPlan(ostream& out, const TaskBook& book, const Date& date, int budget,
               const char* name, const Plan& plan)
{
    out << "\n【" << name << "】\n"
        << "任务 " << plan.order.size() << " 项，用时 " << plan.minutes
        << "/" << budget << " 分钟，总分 " << plan.score << "\n";
    set<int> ready = readyAtStart(book);
    int elapsed = 0;
    for (int id : plan.order)
    {
        const Task& item = *book.find(id);  // 调用前已经复核编号和顺序。
        elapsed += item.minutes;
        out << taskLabel(item) << "  " << item.minutes << " 分钟，累计 "
            << elapsed << " 分钟，" << taskScore(item, date) << " 分";
        if (item.before != 0)
            out << "，前置 #" << item.before;
        out << '\n';
        ready.insert(id);
    }
    if (plan.order.empty())
        out << "没有可安排的任务。\n";

    out << "未安排原因\n";
    bool skipped = false;
    for (const Task* item : rankedTasks(book, date))
    {
        if (ready.count(item->id))
            continue;
        skipped = true;
        out << taskLabel(*item) << "  "
            << skippedReason(*item, budget, budget - plan.minutes, ready) << '\n';
    }
    if (!skipped)
        out << "无\n";
    out << "已核对用时、前置顺序、完成状态和重复编号。\n";
}
