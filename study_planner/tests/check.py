"""编译后运行 python3 tests/check.py。测试的数据文件只写入临时目录。"""

from datetime import date
from itertools import combinations
from pathlib import Path
from tempfile import TemporaryDirectory
import re
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
DAY = date(2026, 12, 16)
PROGRAM = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else HERE.parent / "planner"
if not PROGRAM.is_file() and PROGRAM.with_suffix(".exe").is_file():
    PROGRAM = PROGRAM.with_suffix(".exe")


def fixture(name):
    return (HERE / name).read_text(encoding="utf-8")


def run(folder, text, demo=False, status=0):
    args = [str(PROGRAM)] + (["--demo"] if demo else [])
    result = subprocess.run(
        args, cwd=folder, input=text, capture_output=True, encoding="utf-8", timeout=60
    )
    assert result.returncode == status, result.stderr
    assert "Sanitizer" not in result.stderr and "runtime error" not in result.stderr
    return result.stdout + result.stderr


def enumerate_answers():
    tasks = {}
    ready = {0}
    for row in fixture("sample.tsv").splitlines()[1:]:
        id_, _, _, deadline, minutes, importance, done, parent = row.split("\t")
        if int(done):
            ready.add(int(id_))
            continue
        days = (date.fromisoformat(deadline) - DAY).days
        # 独立按题目说明实现打分，并枚举任务组合。
        score = sum(points for upper, points in [(7, 8), (3, 10), (1, 12), (0, 15), (-1, 15)]
                    if days <= upper) + 8 * int(importance)
        tasks[int(id_)] = (int(minutes), score, int(parent))

    best = [0] * 1441
    for size in range(len(tasks) + 1):
        for group in combinations(tasks, size):
            available = set(group) | ready
            if not all(tasks[key][2] in available for key in group):
                continue
            minutes = sum(tasks[key][0] for key in group)
            score = sum(tasks[key][1] for key in group)
            if minutes <= 1440:
                best[minutes] = max(best[minutes], score)
    for i in range(1, len(best)):
        best[i] = max(best[i], best[i - 1])
    return tasks, ready, best


def check_plans(folder):
    output = run(folder, fixture("demo.in"), demo=True)
    saved = folder / f"demo_plan_{DAY}.txt"
    assert saved.read_text(encoding="utf-8") == fixture("expected_90.txt")
    assert "单项用时超过可用时间" in output and "前置 #3 未完成且未安排" in output
    assert output.index("#3 [高级语言程序设计] 补齐边界测试  今日截止") < output.index(
        "#2 [大学英语] 完成阅读练习  今日截止"
    )
    tasks, ready, best = enumerate_answers()
    # 原清单存在，每次拒绝覆盖。旧清单仍保持不变。
    inputs = "".join(f"7\n{b}\n3\nn\n" for b in range(1441)) + "0\n"
    output = run(folder, inputs, demo=True)
    reports = output.split(f"{DAY} 学习清单，可用 ")[1:]
    assert len(reports) == 1441
    for budget, report in enumerate(reports):
        for method in ("优先级法", "背包法"):
            plan = report.split(f"【{method}】", 1)[1].split("未安排原因", 1)[0]
            ids = [int(x) for x in re.findall(r"^#(\d+) ", plan, re.M)]
            finished = ready.copy()
            time = value = 0
            for id_ in ids:
                minutes, score, parent = tasks[id_]
                assert id_ not in finished and parent in finished, (budget, method, ids)
                finished.add(id_)
                time += minutes
                value += score
            assert time <= budget and f"任务 {len(ids)} 项，用时 {time}/{budget} 分钟，总分 {value}" in plan
            if method == "背包法":
                assert value == best[budget], (budget, value, best[budget])
            else:
                assert all(key in finished or parent not in finished or mins > budget - time
                           for key, (mins, _, parent) in tasks.items())
    assert saved.read_text(encoding="utf-8") == fixture("expected_90.txt")
    print("通过 1441 种时间上限。两种算法均满足限制，背包总分与穷举一致。")


def check_storage(folder):
    taskfile = folder / "tasks.tsv"
    assert not taskfile.exists()
    output = run(folder, "1\n9\n7\n0\n3\n0\n")
    assert "没有符合条件的任务" in output and "任务 0 项，用时 0/0 分钟" in output
    run(folder, fixture("edit.in"))
    output = run(folder, fixture("reload.in"))
    assert "复习矩阵  已完成" in output and "用时 30 分钟" in output
    assert "用时 20/20 分钟" in output and "50.0%" in output

    old = taskfile.read_bytes()
    output = run(folder, "2\n高等代数\n复习矩阵\n2026-12-17\n45\n3\n0\n0\n4\n1\ny\n0\n")
    assert "截止日重复" in output and "仍需要这项前置任务" in output
    output = run(folder, "5\n1\ny\n5\n2\ny\n3\n1\n\n\n\n\n\n2\n0\n5\n1\ny\n0\n")
    assert "前置任务尚未完成" in output and "循环依赖" in output
    lock = folder / "tasks.tsv.tmp"
    lock.mkdir()
    output = run(folder, "4\n2\ny\n0\n")
    assert "未能保存修改" in output and taskfile.read_bytes() == old
    lock.rmdir()

    output = run(folder, "4\n2\ny\n4\n1\ny\n1\n0\n")
    assert "没有符合条件的任务" in output
    output = run(folder, "2\nC++\n闰日\n1900-02-29\n2000-02-29\n0\nabc\n5\n3\n0\n0\n")
    assert "日期无效" in output and "请输入 1 到 10080" in output
    assert "#3 [C++] 闰日" in output

    for broken in ("", fixture("sample.tsv").replace("2026-12-15", "2026-02-29", 1)):
        taskfile.write_text(broken, encoding="utf-8")
        output = run(folder, "0\n", status=1)
        assert "原文件已保留" in output and taskfile.read_text(encoding="utf-8") == broken
    print("通过录入、修改、删除、重启读档、循环依赖、判重、无效日期和写入保护测试。")


if __name__ == "__main__":
    if not PROGRAM.is_file():
        raise SystemExit("请先编译，再运行本脚本。也可传入可执行文件路径。")
    with TemporaryDirectory() as temp:
        folder = Path(temp)
        (folder / "tests").mkdir()
        shutil.copy(HERE / "sample.tsv", folder / "tests")
        check_plans(folder)
        check_storage(folder)
