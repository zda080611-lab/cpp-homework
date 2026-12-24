#ifndef STUDY_PLANNER_H
#define STUDY_PLANNER_H

#include "model.h"
#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

// 清单只记录执行顺序和合计数。生成清单不会把任务标记为已经完成。
struct Plan
{
    std::vector<int> ids;
    int minutes = 0;
    int score = 0;
};

inline int daysLeft(const Task& task, const Date& date)
{
    return task.due.serial() - date.serial();
}

// 将截止日期换成紧迫分。截止日当天仍可以正常完成。
inline int urgencyPoints(int days)
{
    if (days < 0)
        return 100;
    if (days == 0)
        return 80;
    if (days == 1)
        return 60;
    if (days <= 3)
        return 40;
    if (days <= 7)
        return 20;
    return 0;
}

inline int priorityScore(const Task& task, const Date& date)
{
    return urgencyPoints(daysLeft(task, date)) + 10 * task.importance;
}

// 只排序指针，任务库的原始顺序保持不变。
using TaskList = std::vector<const Task*>;

inline TaskList pendingByPriority(const std::vector<Task>& tasks, const Date& date)
{
    TaskList pending;
    for (const Task& task : tasks)
    {
        if (!task.done)
            pending.push_back(&task);
    }

    // 同分时再看截止日期、耗时和编号，让多次运行的结果一致。
    std::sort(pending.begin(), pending.end(), [&date](const Task* a, const Task* b)
    {
        int scoreA = priorityScore(*a, date);
        int scoreB = priorityScore(*b, date);
        if (scoreA != scoreB)
            return scoreA > scoreB;
        if (a->due.serial() != b->due.serial())
            return a->due.serial() < b->due.serial();
        if (a->minutes != b->minutes)
            return a->minutes < b->minutes;
        return a->id < b->id;
    });
    return pending;
}

inline void appendTask(Plan& plan, const Task& task, const Date& date)
{
    plan.ids.push_back(task.id);
    plan.minutes += task.minutes;
    plan.score += priorityScore(task, date);
}

// 例如，报告依赖实验。实验已经做完或排在报告之前，都能满足条件。
inline std::set<int> completedIds(const std::vector<Task>& tasks)
{
    std::set<int> completed;
    for (const Task& task : tasks)
    {
        if (task.done)
            completed.insert(task.id);
    }
    return completed;
}

// 方法一：每次选出当前能做、剩余时间也足够的最高分任务。
inline Plan makeGreedyPlan(const std::vector<Task>& tasks, const Date& date, int budget)
{
    Plan plan;
    TaskList pending = pendingByPriority(tasks, date);
    std::set<int> ready = completedIds(tasks);

    while (plan.minutes < budget)
    {
        const Task* choice = nullptr;
        for (const Task* task : pending)
        {
            if (ready.count(task->id))
                continue;
            if (task->prerequisite != 0 && !ready.count(task->prerequisite))
                continue;
            if (task->minutes > budget - plan.minutes)
                continue;

            choice = task;
            break;
        }

        // 所有剩下的任务都做不了，哪怕时间还有剩余也应结束。
        if (choice == nullptr)
            break;

        appendTask(plan, *choice, date);
        ready.insert(choice->id);
        // 回到表头重新找。刚刚满足前置条件的任务可能分数更高。
    }
    return plan;
}

// 方法二：每项任务最多有一个前置，因此未完成任务可以分成几棵树。
// 先序遍历让一棵子树占据一段连续的位置，方便整段跳过。
struct TreeOrder
{
    TaskList nodes;
    std::vector<std::size_t> after;  // after[i] 是以 i 为根的子树之后的第一个下标
};

using ChildMap = std::map<int, TaskList>;

inline void visitTree(const Task* root, const ChildMap& children, TreeOrder& order)
{
    std::size_t i = order.nodes.size();
    order.nodes.push_back(root);
    order.after.push_back(0);

    auto it = children.find(root->id);
    if (it != children.end())
    {
        for (const Task* child : it->second)
            visitTree(child, children, order);
    }

    order.after[i] = order.nodes.size();
}

inline TreeOrder buildTreeOrder(const std::vector<Task>& tasks, const Date& date)
{
    TreeOrder order;
    TaskList roots;
    ChildMap children;
    std::set<int> completed = completedIds(tasks);

    for (const Task* task : pendingByPriority(tasks, date))
    {
        int parent = task->prerequisite;
        if (parent == 0 || completed.count(parent))
            roots.push_back(task);
        else
            children[parent].push_back(task);
    }
    for (const Task* root : roots)
        visitTree(root, children, order);
    return order;
}

// 控制二维表的内存和递归深度。超过范围时，菜单仍可使用优先级法。
const int MAX_DP_TASKS = 2000;

inline bool canUseKnapsack(const std::vector<Task>& tasks)
{
    int count = 0;
    for (const Task& task : tasks)
    {
        if (!task.done)
            ++count;
    }
    return count <= MAX_DP_TASKS;
}

// 调用前由菜单检查未完成任务数，budget 的单位为分钟，范围 0 至 1440。
inline Plan makeBestPlan(const std::vector<Task>& tasks, const Date& date, int budget)
{
    TreeOrder order = buildTreeOrder(tasks, date);
    std::size_t n = order.nodes.size();
    std::size_t capacity = static_cast<std::size_t>(budget);

    // dp[i][t] 表示从位置 i 开始、还剩 t 分钟时能得到的最高总分。
    // 能走到 i，说明它所有尚未完成的祖先都已被选中。
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(capacity + 1, 0));
    // size_t 不会出现负数，先判断再减一，空表时也能安全结束。
    for (std::size_t i = n; i > 0; )
    {
        --i;
        const Task& task = *order.nodes[i];
        std::size_t cost = static_cast<std::size_t>(task.minutes);
        int value = priorityScore(task, date);
        for (std::size_t t = 0; t <= capacity; ++t)
        {
            // 跳过当前任务，依赖它的所有任务都不能做。
            int skip = dp[order.after[i]][t];
            dp[i][t] = skip;
            if (cost <= t)
            {
                // 选中当前任务，下一个位置的任务就可以参与选择。
                int take = value + dp[i + 1][t - cost];
                dp[i][t] = std::max(skip, take);
            }
        }
    }

    // 从最优总分倒推出选了哪些任务。同分时优先选先遇到的任务。
    Plan plan;
    std::size_t i = 0;
    std::size_t left = capacity;
    while (i < n)
    {
        const Task& task = *order.nodes[i];
        std::size_t cost = static_cast<std::size_t>(task.minutes);
        int value = priorityScore(task, date);
        if (cost <= left && dp[i][left] == value + dp[i + 1][left - cost])
        {
            appendTask(plan, task, date);
            left -= cost;
            ++i;
        }
        else
        {
            i = order.after[i];
        }
    }
    return plan;
}

// 保存之前独立复查清单。只接受真实存在、未完成且不重复的任务。
inline bool checkPlan(const TaskBook& book, const Plan& plan, const Date& date,
                      int budget, std::string& error)
{
    std::set<int> ready = completedIds(book.all());
    int total = 0;
    int score = 0;

    for (int id : plan.ids)
    {
        const Task* task = book.find(id);
        if (task == nullptr || ready.count(id))
        {
            error = "任务不存在、已完成或被重复安排。";
            return false;
        }
        if (task->prerequisite != 0 && !ready.count(task->prerequisite))
        {
            error = "编号 " + std::to_string(id) + " 的前置任务还没安排。";
            return false;
        }
        if (task->minutes > budget - total)
        {
            error = "累计用时超过可用时间。";
            return false;
        }
        total += task->minutes;
        score += priorityScore(*task, date);
        ready.insert(id);
    }

    if (total != plan.minutes || score != plan.score)
    {
        error = "清单合计用时或总分有误。";
        return false;
    }
    return true;
}

#endif
