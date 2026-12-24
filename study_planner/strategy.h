#ifndef STRATEGY_H
#define STRATEGY_H

#include "task.h"
#include <iosfwd>

struct Plan
{
    std::vector<int> order;
    int minutes = 0;
    int score = 0;
};

int daysLeft(const Task& item, const Date& date);
int urgency(int days);
int taskScore(const Task& item, const Date& date);
std::string dueStatus(int days);
std::vector<const Task*> rankedTasks(const TaskBook& book, const Date& date);

// 菜单用基类的引用或指针调用 build。运行时由派生类决定所用算法。
class Strategy
{
public:
    virtual ~Strategy() = default;
    virtual const char* name() const = 0;
    virtual Plan build(const TaskBook& book, const Date& date, int budget) const = 0;
};

class PriorityStrategy : public Strategy
{
public:
    const char* name() const override;
    Plan build(const TaskBook& book, const Date& date, int budget) const override;
};

class KnapsackStrategy : public Strategy
{
public:
    const char* name() const override;
    Plan build(const TaskBook& book, const Date& date, int budget) const override;
};

bool verifyPlan(const TaskBook& book, const Date& date, int budget, const Plan& plan);
void printPlan(std::ostream& out, const TaskBook& book, const Date& date, int budget,
               const char* name, const Plan& plan);

#endif
