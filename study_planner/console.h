#ifndef CONSOLE_H
#define CONSOLE_H

#include "task.h"
#include <string>

// 取消或遇到 EOF 时，由主菜单统一处理，不留下只输入到一半的任务。
struct CancelInput {};
struct EndInput {};

std::string askLine(const std::string& prompt);
std::string askText(const std::string& prompt, const std::string& old = "");
int askInt(const std::string& prompt, int low, int high, int old = -1);
Date askDate(const std::string& prompt, const Date& old);
bool confirm(const std::string& prompt);

void printTask(const Task& task, const Date& date);
void printTotals(const TaskBook& book, const Date& date);
void printRanking(const TaskBook& book, const Date& date);

#endif
