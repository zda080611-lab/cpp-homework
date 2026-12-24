"""分别验证预期的编译成功、链接成功、编译错误与链接错误。"""

from pathlib import Path
from tempfile import TemporaryDirectory
import os
import subprocess


def run(compiler, folder, args, should_succeed):
    command = [compiler, "-std=c++17", *args]
    result = subprocess.run(command, cwd=folder, capture_output=True, text=True)
    if (result.returncode == 0) != should_succeed:
        raise RuntimeError(f"{command}: {result.stderr}")


def check(compiler, folder, name, sources, compiles, links):
    work = folder / name
    work.mkdir()
    objects = []
    for filename, code in sources.items():
        (work / filename).write_text(code, encoding="utf-8")
        target = filename.removesuffix(".cpp") + ".o"
        run(compiler, work, ["-c", filename, "-o", target], compiles)
        objects.append(target)
    if not compiles:
        print(name, "编译阶段失败，符合预期")
        return
    run(compiler, work, [*objects, "-o", "program"], links)
    print(name, "编译通过，链接" + ("通过" if links else "失败，符合预期"))


def main():
    cases = [
        ("case1", {"a.cpp": "void f(int, int) {}\nint main() { f(1); }\n"}, False, False),
        ("case2", {"a.cpp": "void f(int);\nint main() { f(1); }\n"}, True, False),
        ("case3", {"a.cpp": "void f(int);\nint main() {}\n"}, True, True),
        ("case4", {"a.cpp": "void f(int) {}\nint main() {}\n",
                   "b.cpp": "void f(int) {}\n"}, True, False),
    ]
    with TemporaryDirectory() as temp:
        for name, sources, compiles, links in cases:
            check(os.environ.get("CXX", "c++"), Path(temp), name, sources, compiles, links)


if __name__ == "__main__":
    main()
