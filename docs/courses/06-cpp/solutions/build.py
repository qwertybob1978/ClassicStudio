#!/usr/bin/env python3
"""Builds and runs the solutions of course 6 with the flags the course asks for.

    python build.py [chapter numbers...]

Needs g++ on the PATH (MinGW on Windows). Chapters 16 to 23 also compile PanelsPP against its fake backend.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
PANELS = HERE.parents[3] / "platforms" / "panelspp"
FLAGS = ["-Wall", "-Wextra", "-Werror", "-pedantic"]


def build(source, folder):
    chapter = int(source.name[2:4])
    standard = "-std=c++11" if source.stem.endswith("_cpp11") else "-std=c++98"
    command = ["g++", standard, *FLAGS, "-I", str(HERE), str(source)]
    if 16 <= chapter <= 23:
        command += ["-I", str(PANELS / "include"), "-I", str(PANELS / "tests"),
                    *(f"-I{example}" for example in sorted((PANELS / "examples").iterdir())),
                    *(str(path) for path in sorted((PANELS / "src").glob("*.cpp")))]
    program = Path(folder) / (source.stem + ".exe")
    subprocess.run([*command, "-o", str(program)], check=True)
    subprocess.run([str(program)], check=True, cwd=folder)


def main():
    wanted = {int(argument) for argument in sys.argv[1:]}
    failed = []
    with tempfile.TemporaryDirectory() as folder:
        for source in sorted(HERE.glob("ch*.cpp")):
            if wanted and int(source.name[2:4]) not in wanted:
                continue
            print(source.name, flush=True)
            try:
                build(source, folder)
            except subprocess.CalledProcessError:
                failed.append(source.name)
    print("failed: " + ", ".join(failed) if failed else "all passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
