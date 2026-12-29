#!/usr/bin/env python3
"""Check your own answer to an exercise.

  python3 tools/try.py 06-02 3

This looks for my-work/06-02/ex3.c, compiles it, runs it and compares what it prints
with the expected output. If your answer has several files, put them all in a folder:
my-work/06-02/ex3/. Your files are only read, never changed.
"""
import shutil
import sys
import tempfile
from pathlib import Path

import booklib as lib

FLAGS = ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]


def your_files(chapter_id, number, suffix):
    """(folder, [source names]) for the reader's answer, or None."""
    base = lib.WORK / chapter_id
    if (base / f"ex{number}{suffix}").is_file():
        return base, [f"ex{number}{suffix}"]
    folder = base / f"ex{number}"
    if folder.is_dir() and (names := sorted(p.name for p in folder.glob(f"*{suffix}"))):
        return folder, names
    return None


def indent(text):
    return "\n".join("    " + line for line in text.rstrip("\n").split("\n"))


def main():
    if len(sys.argv) != 3 or not sys.argv[2].isdigit():
        print(__doc__)
        return 2
    chapter_id, number = sys.argv[1], int(sys.argv[2])
    paths = lib.find_chapters(chapter_id)
    if not paths:
        print(f"There is no chapter {chapter_id}.")
        return 2
    chapter = lib.Chapter(paths[0])
    task = chapter.tasks().get(number)
    if task is None:
        print(f"Chapter {chapter_id} has no exercise {number}.")
        return 2
    solution = chapter.solution(task)
    if solution is None or "not-tested" in solution.opts:
        print(f"Exercise {number} has no program to check. Compare with the solution instead.")
        return 2
    found = your_files(chapter_id, number, Path(solution.file).suffix)
    if found is None:
        print(f"Save your answer as my-work/{chapter_id}/ex{number}{Path(solution.file).suffix} "
              "and run this again.")
        return 2
    folder, sources = found
    cases = [c for c in chapter.outputs(solution) if "tool" not in c.opts]
    if not cases:
        print(f"Exercise {number} has no expected output to compare with.")
        return 2

    lib.set_limits()
    with tempfile.TemporaryDirectory(prefix="cbook-") as tmp:
        work = Path(tmp) / chapter.slug
        work.mkdir()
        chapter.extract(work)                       # data files the program may need
        for item in folder.iterdir():
            if item.is_file():
                shutil.copy(item, work)
        extra = FLAGS if "sanitize-off" not in solution.opts else ["-g"]
        built = lib.run_plain(lib.build_command(solution, sources, "prog", extra), work,
                              lib.clean_env(work))
        if built.err.strip():
            print("The compiler says:\n" + indent(built.err))
        if built.status != 0:
            print("\nNOT YET: your program does not compile. Fix the first error first.")
            return 1
        for i, case in enumerate(cases, 1):
            if not case.text.strip():
                print("The expected output is missing from the chapter. This is a book error.")
                return 2
            opts = lib.run_opts(solution, case)
            env = lib.clean_env(work, opts.get("env", ""))
            typed = str(opts.get("input", ""))
            res = lib.run_terminal(["./prog", *lib.shlex.split(str(opts.get("args", "")))],
                                   work, env, typed, limit=10)
            want = str(opts.get("exit", 0))
            name = f"Test {i} of {len(cases)}"
            if res.trouble:
                print(f"NOT YET. {name}: your program is {res.trouble}.")
                print("It printed:\n" + indent(res.out[:600]))
                return 1
            if "varying-output" in solution.opts:
                same = lib.re.search(case.opts.get("match", ""), res.out) is not None
            else:
                same = lib.same_text(case.text, res.out)
            if not same:
                print(f"NOT YET. {name}: the output is different.")
                print("Expected:\n" + indent(case.text) + "\nYour program:\n" + indent(res.out))
                return 1
            if want not in ("any", str(res.status)):
                print(f"NOT YET. {name}: the output is right, but the exit status is "
                      f"{res.status}, not {want}.")
                return 1
        if built.err.strip():
            print("\nALMOST: the output is right, but fix the compiler warnings above.")
            return 1
    print(f"PASSED. You can tick exercise {number} on the chapter page.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
