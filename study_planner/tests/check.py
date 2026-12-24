"""可选的独立检查。先编译主程序，再在工程目录执行 python3 tests/check.py。"""

import itertools
import re
import shutil
import subprocess
import tempfile
from datetime import date
from pathlib import Path

TESTS = Path(__file__).resolve().parent
PROGRAM = TESTS.parent / ("planner.exe" if (TESTS.parent / "planner.exe").exists() else "planner")
DAY = date(2026, 12, 16)


def run(folder, inputs, demo=False, expected_code=0):
    args = [str(PROGRAM)]
    if demo:
        args.append("--demo")
    result = subprocess.run(args, cwd=folder, input=inputs, capture_output=True,
                            encoding="utf-8", timeout=60)
    assert result.returncode == expected_code, result.stderr
    return result.stdout + result.stderr


def fixture(name):
    return (TESTS / name).read_text(encoding="utf-8")


def read_sample():
    tasks = {}
    done = {0}  # 没有前置的任务随时可以开始
    for line in fixture("sample.tsv").splitlines()[1:]:
        key, _, _, due, minutes, weight, finished, parent = line.split("\t")
        if finished == "1":
            done.add(int(key))
            continue
        days = (date.fromisoformat(due) - DAY).days
        # 每提前跨过一个时间分界点，紧迫分增加 20。
        score = 10 * int(weight) + sum(20 for d in (8, 4, 2, 1, 0) if days < d)
        tasks[int(key)] = (int(minutes), score, int(parent))
    return tasks, done


def exhaustive_scores(tasks, done):
    # 穷举 9 项未完成任务的 2^9 种组合，独立计算每个时间上限的最优总分。
    best = [0] * 1441
    for count in range(len(tasks) + 1):
        for ids in itertools.combinations(tasks, count):
            available = set(ids) | done
            if any(tasks[i][2] not in available for i in ids):
                continue
            cost = sum(tasks[i][0] for i in ids)
            score = sum(tasks[i][1] for i in ids)
            if cost <= 1440:
                best[cost] = max(best[cost], score)
    for i in range(1, 1441):
        best[i] = max(best[i], best[i - 1])
    return best


def check_budgets(folder):
    tasks, done = read_sample()
    best = exhaustive_scores(tasks, done)
    # 演示清单已存在，每次输入 n 只预览，保留原清单。
    inputs = "".join(f"7\n{b}\n3\nn\n" for b in range(1441)) + "0\n"
    text = run(folder, inputs, demo=True)
    plans = text.split(f"学习清单  {DAY}  可用 ")[1:]
    assert len(plans) == 1441
    for budget, plan in enumerate(plans):
        for method in ("优先级法", "背包法"):
            block = plan.split(f"【{method}】")[1].split("未安排的任务及原因")[0]
            ids = [int(i) for i in re.findall(r"^\d+\. #(\d+)", block, re.M)]
            seen = done.copy()
            for i in ids:
                assert i not in seen and tasks[i][2] in seen, (budget, method, ids)
                seen.add(i)
            cost = sum(tasks[i][0] for i in ids)
            score = sum(tasks[i][1] for i in ids)
            assert cost <= budget
            assert f"安排 {len(ids)} 项，用时 {cost}/{budget} 分钟" in block
            assert f"余 {budget-cost} 分钟，总分 {score}。" in block
            if method == "背包法":
                assert score == best[budget], (budget, score, best[budget])
    print("通过 1441 种可用时长的检查。两种方法均满足约束，背包总分与穷举一致。")


def check_storage(folder):
    data = folder / "tasks.tsv"
    assert not data.exists()
    run(folder, fixture("edit.in"))
    text = run(folder, fixture("reload.in"))
    assert "复习矩阵  已完成" in text and "预计 30 分钟" in text
    assert "安排 1 项，用时 20/20 分钟" in text and "50.0%" in text
    original = data.read_bytes()
    text = run(folder, "2\n高等代数\n复习矩阵\n2026-12-17\n45\n3\n0\n0\n4\n1\ny\n0\n")
    assert "完全相同" in text and "仍依赖" in text and data.read_bytes() == original
    text = run(folder, "5\n1\ny\n3\n1\n\n\n\n\n\n2\n0\n0\n")
    assert "循环依赖" in text
    text = run(folder, "4\n2\ny\n4\n1\ny\n1\n0\n")
    assert "没有符合条件的任务" in text
    broken = b"STUDY_V1\t2\n1\tC++\tTEST\t2026-02-29\t5\t1\t0\t0\n"
    data.write_bytes(broken)
    text = run(folder, "0\n", expected_code=1)
    assert "第 2 行错误" in text and data.read_bytes() == broken
    print("通过修改、保存、重载、判重、前置依赖、删除和坏文件保护检查。")


if __name__ == "__main__":
    if not PROGRAM.is_file():
        raise SystemExit("请先在工程目录把 main.cpp 编译为 planner 或 planner.exe。")
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        (work / "tests").mkdir()
        shutil.copy(TESTS / "sample.tsv", work / "tests")
        run(work, fixture("demo.in"), demo=True)
        saved = work / f"demo_plan_{DAY}.txt"
        assert saved.read_text(encoding="utf-8") == fixture("expected_90.txt")
        check_budgets(work)
        check_storage(work)
