#include "task.h"

#include <algorithm>
#include <climits>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <utility>

using namespace std;

Date::Date() : Date(2000, 1, 1)
{
}

Date::Date(int year, int month, int day)
    : year_(year), month_(month), day_(day)
{
}

bool Date::leapYear(int year)
{
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

int Date::monthLength(int year, int month)
{
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && leapYear(year))
        return 29;
    return days[month - 1];
}

bool Date::parse(const string& text, Date& result)
{
    if (text.size() != 10 || text[4] != '-' || text[7] != '-')
        return false;

    for (size_t i = 0; i < text.size(); ++i)
    {
        if (i != 4 && i != 7 && (text[i] < '0' || text[i] > '9'))
            return false;
    }

    int year, month, day;
    if (!parseNumber(text.substr(0, 4), 1, 9999, year)
        || !parseNumber(text.substr(5, 2), 1, 12, month)
        || !parseNumber(text.substr(8, 2), 1, monthLength(year, month), day))
        return false;

    result = Date(year, month, day);
    return true;
}

Date Date::today()
{
    time_t now = time(nullptr);
    const tm* value = localtime(&now);
    if (!value)
        throw runtime_error("读取本机日期失败。");
    return Date(1900 + value->tm_year, 1 + value->tm_mon, value->tm_mday);
}

string Date::text() const
{
    ostringstream out;
    out << setfill('0') << setw(4) << year_ << '-'
        << setw(2) << month_ << '-' << setw(2) << day_;
    return out.str();
}

int Date::dayNumber() const
{
    // 先数以前年份的闰日，再加上今年已经经过的整月和天数。
    int y = year_ - 1;
    int result = 365 * y + y / 4 - y / 100 + y / 400;
    for (int m = 1; m < month_; ++m)
        result += monthLength(year_, m);
    return result + day_;
}

string trim(const string& text)
{
    const char* spaces = " \t\r\n";
    size_t begin = text.find_first_not_of(spaces);
    if (begin == string::npos)
        return "";
    size_t end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

bool parseNumber(const string& text, int low, int high, int& result)
{
    // 程序的整数输入均为非负数。转换前先检查溢出。
    string s = trim(text);
    if (s.empty())
        return false;
    int value = 0;
    for (char c : s)
    {
        if (c < '0' || c > '9')
            return false;
        int digit = c - '0';
        if (value > (INT_MAX - digit) / 10)
            return false;
        value = 10 * value + digit;
    }

    if (value < low || value > high)
        return false;
    result = value;
    return true;
}

namespace
{
    bool cleanText(const string& text)
    {
        if (trim(text).empty())
            return false;
        for (char c : text)
        {
            auto byte = static_cast<unsigned char>(c);
            if (byte < 32 || byte == 127)
                return false;
        }
        return true;
    }

    vector<string> splitTab(string line)
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        vector<string> fields(1);
        for (char c : line)
        {
            if (c == '\t')
                fields.push_back("");
            else
                fields.back() += c;
        }
        return fields;
    }

    bool decode(const vector<string>& fields, Task& item)
    {
        int done = 0;
        if (fields.size() != 8
            || !parseNumber(fields[0], 1, INT_MAX, item.id)
            || !Date::parse(fields[3], item.due)
            || !parseNumber(fields[4], 1, MAX_TASK_MINUTES, item.minutes)
            || !parseNumber(fields[5], 1, 5, item.importance)
            || !parseNumber(fields[6], 0, 1, done)
            || !parseNumber(fields[7], 0, INT_MAX, item.before))
            return false;

        item.course = fields[1];
        item.title = fields[2];
        item.done = (done == 1);
        return true;
    }
}

bool writeFile(const string& path, const string& content, string& error)
{
    // 临时文件与目标放在同一文件系统上，写完并关闭后才替换目标。
    // 用临时目录占位，两个程序不会同时打开同一个临时文件。
    namespace fs = filesystem;
    error_code ec;
    fs::path destination(path);
    fs::path temporary = path + ".tmp";
    if (!fs::create_directory(temporary, ec))
    {
        error = "无法创建 " + temporary.string() + "，请检查目录和权限。";
        return false;
    }

    fs::path file = temporary / "content";
    ofstream out(file, ios::binary);
    out << content;
    out.close();
    bool success = static_cast<bool>(out);
    if (!success)
    {
        error = "文件写入失败。";
    }
    else
    {
        fs::rename(file, destination, ec);
        success = !ec;
        if (!success)
            error = "无法更新 " + path + "，请检查路径和文件占用。";
    }
    fs::remove(file, ec);
    fs::remove(temporary, ec);
    return success;
}

const vector<Task>& TaskBook::tasks() const
{
    return items_;
}

int TaskBook::indexOf(int id) const
{
    for (size_t i = 0; i < items_.size(); ++i)
    {
        if (items_[i].id == id)
            return static_cast<int>(i);
    }
    return -1;
}

const Task* TaskBook::find(int id) const
{
    int index = indexOf(id);
    return index < 0 ? nullptr : &items_[static_cast<size_t>(index)];
}

bool TaskBook::validate(string& error) const
{
    map<int, const Task*> byId;
    set<tuple<string, string, int>> seen;
    for (const Task& item : items_)
    {
        string prefix = "#" + to_string(item.id) + " ";
        if (item.id <= 0 || item.id >= nextId_ || byId.count(item.id))
        {
            error = prefix + "编号冲突或超出范围。";
            return false;
        }
        if (!cleanText(item.course) || !cleanText(item.title)
            || item.minutes < 1 || item.minutes > MAX_TASK_MINUTES
            || item.importance < 1 || item.importance > 5 || item.before < 0)
        {
            error = prefix + "课程、名称、用时、重要度或前置编号不合法。";
            return false;
        }
        auto key = make_tuple(trim(item.course), trim(item.title), item.due.dayNumber());
        if (!seen.insert(key).second)
        {
            error = prefix + "与已有任务的课程、名称和截止日重复。";
            return false;
        }
        byId[item.id] = &item;
    }

    for (const Task& item : items_)
    {
        if (item.before == 0)
            continue;

        auto parent = byId.find(item.before);
        if (parent == byId.end())
        {
            error = taskLabel(item) + " 的前置编号不存在。";
            return false;
        }
        if (item.done && !parent->second->done)
        {
            error = taskLabel(item) + " 的前置任务尚未完成。";
            return false;
        }
    }

    // 每个结点最多有一个前置。走过任务总数仍未停下，必然重复经过某项任务。
    for (const Task& item : items_)
    {
        int parent = item.before;
        for (size_t steps = 0; parent != 0; ++steps)
        {
            if (steps >= items_.size())
            {
                error = taskLabel(item) + " 存在循环依赖。";
                return false;
            }
            parent = byId.at(parent)->before;
        }
    }
    return true;
}

bool TaskBook::add(Task& item, string& error)
{
    if (items_.size() >= MAX_TASKS || nextId_ == INT_MAX)
    {
        error = "任务数量或编号达到上限。";
        return false;
    }

    Task candidate = item;
    candidate.id = nextId_++;
    items_.push_back(candidate);
    if (!validate(error))
    {
        items_.pop_back();
        --nextId_;
        return false;
    }
    item = candidate;
    return true;
}

bool TaskBook::edit(const Task& item, string& error)
{
    int index = indexOf(item.id);
    if (index < 0)
    {
        error = "找不到要修改的任务。";
        return false;
    }

    Task& target = items_[static_cast<size_t>(index)];
    Task old = target;
    target = item;
    if (validate(error))
        return true;

    target = old;
    return false;
}

bool TaskBook::erase(int id, string& error)
{
    int index = indexOf(id);
    if (index < 0)
    {
        error = "找不到要删除的任务。";
        return false;
    }

    for (const Task& item : items_)
    {
        if (item.before == id)
        {
            error = taskLabel(item) + " 仍需要这项前置任务。";
            return false;
        }
    }
    items_.erase(items_.begin() + index);
    return true;
}

bool TaskBook::load(const string& path, string& error)
{
    namespace fs = filesystem;
    error_code ec;
    bool exists = fs::exists(path, ec);
    if (!exists && !ec)
    {
        *this = TaskBook();
        return true;
    }
    if (!fs::is_regular_file(path, ec))
    {
        error = path + " 不是可读的普通文件。";
        return false;
    }

    ifstream in(path, ios::binary);
    string line;
    TaskBook candidate;
    if (!getline(in, line))
    {
        error = "无法读取任务文件的文件头。";
        return false;
    }

    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        line.erase(0, 3);
    auto header = splitTab(line);
    if (header.size() != 2 || header[0] != "STUDY_V1"
        || !parseNumber(header[1], 1, INT_MAX, candidate.nextId_))
    {
        error = "任务文件头无效。";
        return false;
    }

    int row = 1;
    while (getline(in, line))
    {
        ++row;
        Task item;
        if (candidate.items_.size() >= MAX_TASKS || !decode(splitTab(line), item))
        {
            error = "第 " + to_string(row) + " 行无效或任务数超出上限。";
            return false;
        }
        candidate.items_.push_back(item);
    }
    if (in.bad() || !in.eof())
    {
        error = "未能读完整个任务文件。";
        return false;
    }
    if (!candidate.validate(error))
        return false;

    *this = std::move(candidate);
    return true;
}

bool TaskBook::save(const string& path, string& error) const
{
    ostringstream out;
    out << "STUDY_V1\t" << nextId_ << '\n';
    for (const Task& item : items_)
    {
        out << item.id << '\t' << item.course << '\t' << item.title << '\t'
            << item.due.text() << '\t' << item.minutes << '\t' << item.importance
            << '\t' << item.done << '\t' << item.before << '\n';
    }
    return writeFile(path, out.str(), error);
}

string taskLabel(const Task& item)
{
    return "#" + to_string(item.id) + " [" + item.course + "] " + item.title;
}
