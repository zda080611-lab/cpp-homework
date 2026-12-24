#ifndef STUDY_PLANNER_MODEL_H
#define STUDY_PLANNER_MODEL_H

#include <charconv>
#include <climits>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// 去掉首尾空白，保留课程和任务名称中间的空格。
inline std::string trim(const std::string& s)
{
    const char* blanks = " \t\r\n\f\v";
    auto first = s.find_first_not_of(blanks);
    if (first == std::string::npos)
        return "";
    return s.substr(first, s.find_last_not_of(blanks) - first + 1);
}

inline bool parseInt(const std::string& text, int lo, int hi, int& value)
{
    std::string s = trim(text);
    int number;
    const char* end = s.data() + s.size();
    auto result = std::from_chars(s.data(), end, number);
    // 既要能转成整数，又要读完整个字符串，避免把 30min 当成 30。
    if (result.ec != std::errc() || result.ptr != end || number < lo || number > hi)
        return false;
    value = number;
    return true;
}

struct Date
{
    int year = 0;
    int month = 0;
    int day = 0;

    int daysInMonth(int m) const
    {
        const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (m < 1 || m > 12)
            return 0;
        bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
        if (m == 2 && leap)
            return 29;
        return days[m];
    }

    bool valid() const
    {
        return year >= 1 && year <= 9999 && month >= 1 && month <= 12
            && day >= 1 && day <= daysInMonth(month);
    }

    std::string str() const
    {
        std::ostringstream out;
        out << std::setfill('0') << std::setw(4) << year << '-'
            << std::setw(2) << month << '-' << std::setw(2) << day;
        return out.str();
    }

    // 把 0001-01-01 记为第 1 天。两个日期的序号相减就是相隔天数。
    int serial() const
    {
        if (!valid())
            return 0;
        int y = year - 1;
        int days = y * 365 + y / 4 - y / 100 + y / 400;
        for (int m = 1; m < month; ++m)
            days += daysInMonth(m);
        return days + day;
    }
};

inline bool parseDate(const std::string& s, Date& value)
{
    if (s.size() != 10 || s[4] != '-' || s[7] != '-')
        return false;
    for (std::size_t i = 0; i < s.size(); ++i)
    {
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
            return false;
    }
    Date d;
    if (!parseInt(s.substr(0, 4), 1, 9999, d.year)
        || !parseInt(s.substr(5, 2), 1, 12, d.month)
        || !parseInt(s.substr(8, 2), 1, 31, d.day) || !d.valid())
        return false;
    value = d;
    return true;
}

inline Date today()
{
    std::time_t now = std::time(nullptr);
    const std::tm* t = std::localtime(&now);
    if (!t)
        throw std::runtime_error("无法读取本机日期。");
    return {t->tm_year + 1900, t->tm_mon + 1, t->tm_mday};
}

struct Task
{
    int id = 0;
    std::string course;
    std::string title;
    Date due;
    int minutes = 0;
    int importance = 0;
    bool done = false;
    int prerequisite = 0;  // 0 表示没有前置任务，其余值为前置任务编号。
};

// 临时目录与目标文件在同一位置。完整写入后再改名，写入失败时保留旧文件。
inline bool saveText(const std::string& path, const std::string& content,
                     std::string& error)
{
    namespace fs = std::filesystem;
    error.clear();
    std::error_code ec;
    fs::path folder = path + ".tmp";
    if (!fs::create_directory(folder, ec))
    {
        error = "无法创建临时目录 " + folder.string() + "，请检查权限或同名文件。";
        return false;
    }

    fs::path file = folder / "data";
    std::ofstream out(file, std::ios::binary);
    out << content;
    out.close();
    if (!out)
    {
        error = "写入失败，请检查磁盘空间和写入权限。";
    }
    else
    {
        fs::rename(file, path, ec);
        if (ec)
            error = "无法替换文件 " + path + "，请检查文件是否被占用。";
    }
    fs::remove(file, ec);
    fs::remove(folder, ec);
    return error.empty();
}

class TaskBook
{
    std::vector<Task> tasks;
    int nextId = 1;  // 单独保存下一个编号，删除记录后也不会复用旧编号。

    static bool validText(const std::string& text)
    {
        if (trim(text).empty())
            return false;
        for (char byte : text)
        {
            unsigned char ch = static_cast<unsigned char>(byte);
            if (ch < 32 || ch == 127)
                return false;
        }
        return true;
    }

    // 增加、修改和加载共用同一组检查，保证手工编辑文件也不能绕开约束。
    bool validate(std::string& error) const
    {
        error.clear();
        std::map<int, const Task*> byId;
        std::set<std::tuple<std::string, std::string, std::string>> keys;
        for (const Task& task : tasks)
        {
            std::string prefix = "任务 #" + std::to_string(task.id) + " ";
            if (task.id < 1 || task.id >= nextId || byId.count(task.id))
            {
                error = prefix + "编号重复或超出文件头指定的范围。";
                return false;
            }
            byId[task.id] = &task;
            if (!validText(task.course) || !validText(task.title))
            {
                error = prefix + "课程和标题不能为空，也不能含制表符等控制字符。";
                return false;
            }
            if (!task.due.valid() || task.minutes < 1 || task.minutes > 10080
                || task.importance < 1 || task.importance > 5)
            {
                error = prefix + "截止日期、预计用时或重要程度不合法。";
                return false;
            }
            auto key = std::make_tuple(trim(task.course), trim(task.title), task.due.str());
            if (!keys.insert(key).second)
            {
                error = prefix + "与已有任务的课程、标题和截止日期完全相同。";
                return false;
            }
        }

        // 所有编号都已建立索引，前置任务可以出现在文件中的任意位置。
        for (const Task& task : tasks)
        {
            if (task.prerequisite == 0)
                continue;
            std::string prefix = "任务 #" + std::to_string(task.id) + " 的前置任务 #"
                               + std::to_string(task.prerequisite);
            if (!byId.count(task.prerequisite))
            {
                error = prefix + " 不存在。";
                return false;
            }
            if (task.done && !byId.at(task.prerequisite)->done)
            {
                error = prefix + " 尚未完成，不能将后续任务标为已完成。";
                return false;
            }
        }

        // 沿前置编号逐个回溯。若同一次回溯两次经过同一编号，就出现了环。
        std::map<int, int> visitedFrom;
        for (const Task& start : tasks)
        {
            int id = start.id;
            while (id != 0)
            {
                if (visitedFrom[id] == start.id)
                {
                    error = "任务 #" + std::to_string(id) + " 出现循环依赖。";
                    return false;
                }
                if (visitedFrom[id] != 0)
                    break;  // 后面是以前已经检查过的链。
                visitedFrom[id] = start.id;
                id = byId.at(id)->prerequisite;
            }
        }
        return true;
    }

    static std::vector<std::string> splitFields(std::string line)
    {
        // 兼容 Windows 的 CRLF 换行，并保留行末空字段，便于检查列数。
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::vector<std::string> fields(1);
        for (char ch : line)
        {
            if (ch == '\t')
                fields.emplace_back();
            else
                fields.back() += ch;
        }
        return fields;
    }

    static bool parseRow(const std::string& line, Task& task, std::string& error)
    {
        error.clear();
        std::vector<std::string> f = splitFields(line);
        if (f.size() != 8)
            error = "每行应有 8 个字段，用制表符分隔。";
        else if (!parseInt(f[0], 1, INT_MAX, task.id))
            error = "任务编号应为正整数。";
        else if (!parseDate(f[3], task.due))
            error = "截止日期应为有效的 YYYY-MM-DD 日期。";
        else if (!parseInt(f[4], 1, 10080, task.minutes))
            error = "预计用时应为 1 至 10080 分钟。";
        else if (!parseInt(f[5], 1, 5, task.importance))
            error = "重要程度应为 1 至 5 的整数。";
        else if (f[6] != "0" && f[6] != "1")
            error = "完成状态应为 0 或 1。";
        else if (!parseInt(f[7], 0, INT_MAX, task.prerequisite))
            error = "前置编号应为非负整数。";
        if (!error.empty())
            return false;
        task.course = f[1];
        task.title = f[2];
        task.done = f[6] == "1";
        return true;
    }

public:
    const std::vector<Task>& all() const
    {
        return tasks;
    }

    const Task* find(int id) const
    {
        for (const Task& task : tasks)
        {
            if (task.id == id)
                return &task;
        }
        return nullptr;
    }

    bool add(Task& item, std::string& error)
    {
        if (nextId == INT_MAX)
        {
            error = "任务编号已用完。";
            return false;
        }
        tasks.push_back(item);
        tasks.back().id = nextId++;
        if (!validate(error))
        {
            tasks.pop_back();
            --nextId;
            return false;
        }
        item.id = tasks.back().id;
        return true;
    }

    bool update(const Task& item, std::string& error)
    {
        for (Task& task : tasks)
        {
            if (task.id == item.id)
            {
                Task old = task;
                task = item;
                if (!validate(error))
                {
                    task = old;
                    return false;
                }
                return true;
            }
        }
        error = "找不到要修改的任务。";
        return false;
    }

    bool remove(int id, std::string& error)
    {
        error.clear();
        for (const Task& task : tasks)
        {
            if (id > 0 && task.prerequisite == id)
            {
                error = "任务 #" + std::to_string(task.id) + " 仍依赖此任务，请先解除依赖。";
                return false;
            }
        }
        for (auto it = tasks.begin(); it != tasks.end(); ++it)
        {
            if (it->id == id)
            {
                tasks.erase(it);
                return true;
            }
        }
        error = "找不到要删除的任务。";
        return false;
    }

    bool save(const std::string& path, std::string& error) const
    {
        std::ostringstream out;
        out << "STUDY_V1\t" << nextId << '\n';
        for (const Task& t : tasks)
        {
            out << t.id << '\t' << t.course << '\t' << t.title << '\t'
                << t.due.str() << '\t' << t.minutes << '\t' << t.importance << '\t'
                << t.done << '\t' << t.prerequisite << '\n';
        }
        return saveText(path, out.str(), error);
    }

    bool load(const std::string& path, std::string& error)
    {
        namespace fs = std::filesystem;
        error.clear();
        std::error_code ec;
        if (!fs::exists(path, ec) && !ec)
        {
            *this = TaskBook();  // 第一次运行还没有数据文件。
            return true;
        }
        if (!fs::is_regular_file(path, ec))
        {
            error = "任务文件路径不是普通文件或无法访问。";
            return false;
        }
        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            error = "无法打开任务文件 " + path + "。";
            return false;
        }

        // 读入临时对象，整份文件通过检查后才替换当前任务。
        TaskBook loaded;
        std::string line;
        std::getline(in, line);
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);  // 忽略部分编辑器添加的 UTF-8 BOM。
        auto header = splitFields(line);
        if (header.size() != 2 || header[0] != "STUDY_V1"
            || !parseInt(header[1], 1, INT_MAX, loaded.nextId))
        {
            error = "文件头错误，应为 STUDY_V1、制表符和下一个任务编号。";
            return false;
        }
        int lineNumber = 1;
        while (std::getline(in, line))
        {
            ++lineNumber;
            Task task;
            if (!parseRow(line, task, error))
            {
                error = "第 " + std::to_string(lineNumber) + " 行错误，" + error;
                return false;
            }
            loaded.tasks.push_back(task);
        }
        if (in.bad() || !in.eof())
        {
            error = "任务文件未能完整读取。";
            return false;
        }
        if (!loaded.validate(error))
            return false;
        *this = std::move(loaded);
        return true;
    }
};

#endif
