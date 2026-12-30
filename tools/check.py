#!/usr/bin/env python3
"""Extract, build and run every example in a chapter.

  python3 tools/check.py 06-02          check one chapter
  python3 tools/check.py 06-02 --fill   also write real output into the .md file
  python3 tools/check.py all            check the whole book
  python3 tools/check.py PATH           check a file or folder, such as tools/sample/

Prints only problems and one summary line per chapter. Exit status 1 means a problem.
"""
import functools
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import booklib as lib
from booklib import BookError

BLANK = "blank: run with --fill"
SANITIZE = ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
REPORTS = ("ERROR: AddressSanitizer", "ERROR: LeakSanitizer", "runtime error:",
           "WARNING: ThreadSanitizer")
WALK = """import gdb

def walk(file, line):
    for _ in range(20000):
        gdb.execute("step", to_string=True)
        here = gdb.selected_frame().find_sal()
        if here.symtab and here.symtab.filename.endswith(file) and here.line == line:
            return
"""
CONSOLE_TOOLS = re.compile(r"(?:^|[|&;]\s*)(gcc|g\+\+|make|cmake|ctest|ninja|gdb|gdb-multiarch|"
                           r"valgrind|objdump|nm|readelf|size|strace|git|cppcheck|clang-tidy|"
                           r"clang-format|gcov|qemu-system-arm|arm-none-eabi-[\w+]+)\b", re.M)
TEMPLATE = {"goals": "goals box", "summary": "summary box", "mistake": "mistake box",
            "mental-model": "mental-model box", "exercise": "exercise"}


@functools.cache
def version(tool):
    text = subprocess.run([tool, "--version"], capture_output=True, text=True).stdout
    m = re.search(r"\b(\d+(?:\.\d+)+)", text)
    return tuple(int(n) for n in m[1].split(".")) if m else (0,)


def missing_tool(needs):
    """The first requirement (such as 'gcc>=13') that this computer does not meet."""
    for need in needs:
        tool, _, least = need.partition(">=")
        if not lib.have(tool):
            return need
        if least and version(tool) < tuple(int(n) for n in least.split(".")):
            return need
    return None


def first_lines(text, count=3):
    return "\n      ".join(line for line in text.strip().split("\n")[:count])


def first_difference(expected, got):
    a, b = expected.rstrip().split("\n"), got.rstrip().split("\n")
    for i in range(max(len(a), len(b))):
        x, y = (t[i].rstrip() if i < len(t) else "(nothing)" for t in (a, b))
        if x != y:
            return f"output line {i + 1}: chapter has '{x}', the program printed '{y}'"
    return "the outputs differ"


class Checker:
    def __init__(self, path, fill=False):
        self.ch = lib.Chapter(path)
        self.fill = fill
        self.fails, self.skips, self.untested, self.edits = [], [], [], {}
        self.passed = 0

    # ---- reporting

    def fail(self, node, text):
        name = node.file or node.opts.get("for") or node.name
        self.fails.append((node.line, f"FAIL {self.ch.id} line {node.line} {name}: {text}"))

    def set_body(self, node, body, why):
        """With --fill, store the new text. Without it, report the problem."""
        if self.fill:
            self.edits[node.line] = (node, body, why)
        else:
            self.fail(node, why)

    # ---- main steps

    def run(self):
        ch = self.ch
        lib.validate(ch)
        self.extract()
        if ch.path.resolve().parent == lib.CONTENT:
            self.check_template()
        jobs = []
        for node in ch.files().values():
            if node.is_program:
                jobs.append((node, self.check_program))
        jobs += [(n, self.check_values) for n in ch.fences("step-through", "memory-diagram")
                 if "for" in n.opts]
        jobs += [(t, self.check_task) for t in ch.tasks().values()]
        group = []
        for n in ch.fences("console"):
            if "continue" in n.opts and group:
                group.append(n)
            else:
                group = [n]
                jobs.append((group, self.check_console))
        with ThreadPoolExecutor(min(8, os.cpu_count() or 2)) as pool:
            list(pool.map(self.do_job, jobs))
        self.apply_edits()

    def do_job(self, job):
        what, method = job
        node = what[0] if isinstance(what, list) else what
        why = node.opts.get("not-tested")
        if why:
            self.untested.append(f"NOT TESTED {self.ch.id} line {node.line} "
                                 f"{node.file or node.name}: {why}")
            return
        needs = str(node.opts.get("needs", "")).split()
        if node.name in ("c", "cpp"):
            needs.append(lib.compiler_of(node))
        elif node.name == "console":
            needs += {t for n in what for t in CONSOLE_TOOLS.findall(
                "\n".join(s[2:] for s in n.body if s.startswith("$ ")))}
        elif "for" in node.opts:
            program = self.ch.program(node)
            if "not-tested" in program.opts:
                return
            needs += ["gdb", *str(program.opts.get("needs", "")).split()]
        if lack := missing_tool(needs):
            self.skips.append(f"SKIPPED {self.ch.id} line {node.line} "
                              f"{node.file or node.name}: needs {lack}")
            return
        before = len(self.fails)
        with tempfile.TemporaryDirectory(prefix="cbook-") as tmp:
            try:
                method(what, Path(tmp))
            except BookError as err:
                self.fail(node, str(err))
        if len(self.fails) == before:
            self.passed += 1

    def extract(self):
        inside = self.ch.path.resolve().parent == lib.CONTENT
        folder = (lib.CODE if inside else lib.TMP / "code") / self.ch.slug
        if folder.exists():
            shutil.rmtree(folder)
        if self.ch.files():
            self.ch.extract(folder)

    def check_template(self):
        """Every normal chapter needs these parts (SPEC.md, CHAPTER TEMPLATE)."""
        part, _, number = self.ch.id.partition("-")
        if int(part) > 20 or number == "99":
            return
        nodes = list(self.ch.walk())
        boxes = {n.name for n in nodes if n.kind == "box"}
        lacks = [text for box, text in TEMPLATE.items() if box not in boxes]
        if not boxes & {"tip", "fun-fact"}:
            lacks.append("tip or fun-fact box")
        if not self.ch.fences("quiz"):
            lacks.append("quiz")
        if not self.ch.fences("memory-diagram", "flow", "layers", "timeline", "memory-map"):
            lacks.append("diagram")
        if lacks:
            self.fails.append((0, f"FAIL {self.ch.id}: missing {', '.join(lacks)}"))

    # ---- building and running

    def copy(self, tmp, name):
        """A fresh copy of the chapter's files, so that runs cannot affect each other."""
        folder = tmp / name / self.ch.slug
        folder.mkdir(parents=True)
        self.ch.extract(folder)
        return folder

    @staticmethod
    def again(folder):
        new = Path(tempfile.mkdtemp(dir=folder.parent)) / folder.name
        lib.copy_folder(folder, new)
        return new

    def show(self, text, folder):
        """Hide the random temporary folder: readers see ~/06-02-title instead."""
        return text.replace(str(folder), f"~/{self.ch.slug}")

    def build(self, node, folder, name, extra=()):
        cmd = lib.build_command(node, lib.program_sources(node), name, extra)
        res = lib.run_plain(cmd, folder, lib.clean_env(folder))
        res.err = self.show(res.err + res.out, folder)
        return res

    def start(self, node, folder, name, case=None, wrap=(), slower=1):
        """Run in a new copy of the folder, so files written by one run cannot affect the next."""
        folder = self.again(folder)
        opts = lib.run_opts(node, case)
        argv = [*wrap, f"./{name}", *lib.shlex.split(str(opts.get("args", "")))]
        full = lib.clean_env(folder, opts.get("env", ""))
        limit = float(node.opts.get("timeout", 5)) * slower
        res = lib.run_terminal(argv, folder, full, str(opts.get("input", "")), limit)
        res.out = self.show(res.out, folder)
        return res

    @staticmethod
    def wanted_status(node, case):
        value = str(lib.run_opts(node, case).get("exit", 0))
        return int(value) if value.isdigit() else value

    def check_program(self, node, tmp):
        cases = self.ch.outputs(node)
        plain = [c for c in cases if "tool" not in c.opts]
        if "starter" in node.opts:
            return                                      # check_task looks at starters
        if "should-fail" in node.opts:
            res = self.build(node, self.copy(tmp, "fail"), "prog")
            if res.status == 0:
                self.fail(node, "should not compile, but it does")
            self.check_reports(node, cases, res, tmp)
            if not cases:
                self.fail(node, "add an output block with tool=compiler")
        elif "broken" in node.opts:
            self.check_broken(node, cases, plain, tmp)
        else:
            self.check_good(node, cases, plain, tmp)

    def check_good(self, node, cases, plain, tmp):
        for case in cases:
            if case not in plain:
                self.fail(case, "only broken or should-fail programs have tool= output")
        for level in ("-O0", "-O2"):
            res = self.build(node, self.copy(tmp, level), "prog", [level])
            if res.status != 0 or res.trouble:
                return self.fail(node, f"does not compile: {res.trouble}{first_lines(res.err)}")
            if res.err.strip():
                return self.fail(node, f"compiler warning at {level}: {first_lines(res.err)}")
        if "build-only" in node.opts or lib.compiler_of(node).startswith("arm-"):
            return None
        sanitize = "sanitize-off" not in node.opts
        if sanitize:
            res = self.build(node, self.copy(tmp, "san"), "prog", SANITIZE)
            if res.status != 0:
                return self.fail(node, f"sanitizer build failed: {first_lines(res.err)}")
        if "threads" in node.opts:
            res = self.build(node, self.copy(tmp, "tsan"), "prog", ["-g", "-fsanitize=thread"])
            if res.status != 0:
                return self.fail(node, f"ThreadSanitizer build failed: {first_lines(res.err)}")
        for case in plain or [None]:
            self.check_case(node, case, tmp, sanitize)
        return None

    def check_case(self, node, case, tmp, sanitize):
        where, varying = case or node, "varying-output" in node.opts
        base = self.start(node, tmp / "-O0" / self.ch.slug, "prog", case)
        if base.trouble:
            return self.fail(where, base.trouble)
        want = self.wanted_status(node, case)
        if want not in ("any", base.status):
            return self.fail(where, f"exit status is {base.status}, expected {want}")

        # Look for hidden bugs before accepting the output.
        def same_as_base(res, name):
            if res.trouble:
                self.fail(where, f"{name}: {res.trouble}")
            elif not varying and (res.status != base.status
                                  or not lib.same_text(res.out, base.out)):
                self.fail(where, f"{name} gives a different result: "
                                 f"{first_difference(base.out, res.out)}")
            else:
                return True
            return False

        if not same_as_base(self.start(node, tmp / "-O2" / self.ch.slug, "prog", case), "-O2"):
            return None
        checks = [("san", "sanitizers")] if sanitize else []
        checks += [("tsan", "ThreadSanitizer")] if "threads" in node.opts else []
        for folder, name in checks:
            res = self.start(node, tmp / folder / self.ch.slug, "prog", case, slower=3)
            report = next((s for s in res.out.split("\n") if any(r in s for r in REPORTS)), "")
            if report:
                return self.fail(where, f"undefined behaviour or memory bug: {report.strip()}")
            if not same_as_base(res, name):
                return None
        if sanitize and lib.have("valgrind"):
            folder = tmp / "-O0" / self.ch.slug
            wrap = ["valgrind", "-q", "--error-exitcode=99", f"--log-file={tmp / 'valgrind.log'}"]
            res = self.start(node, folder, "prog", case, wrap=wrap, slower=10)
            log = (tmp / "valgrind.log").read_text()
            if res.status == 99 and want != 99:
                return self.fail(where, f"Valgrind: {first_lines(log)}")
        elif sanitize:
            self.skips.append(f"SKIPPED {self.ch.id} line {node.line} {node.file}: "
                              "memory check needs valgrind")
        if case is not None:
            self.compare(case, self.pick(node, case, base, tmp, "-O0"), varying)
        elif base.out.strip() and "quiet" not in node.opts:
            self.fail(node, "prints something, but the chapter has no output block for it")
        return None

    def pick(self, node, case, res, tmp, folder):
        """The text to show: the whole terminal, or one stream if stream= is given."""
        stream = case.opts.get("stream")
        if not stream:
            return res.out
        opts = lib.run_opts(node, case)
        cwd = self.again(tmp / folder / self.ch.slug)
        argv = ["./prog", *lib.shlex.split(str(opts.get("args", "")))]
        res = lib.run_plain(argv, cwd, lib.clean_env(cwd, opts.get("env", "")),
                            str(opts.get("input", "")), 5)
        return self.show(res.err if stream == "stderr" else res.out, cwd)

    def check_broken(self, node, cases, plain, tmp):
        if not cases:
            return self.fail(node, "a broken example must show what happens (output block)")
        built = self.build(node, self.copy(tmp, "broken"), "prog")
        shows_compiler = any(c.opts.get("tool") == "compiler" for c in cases)
        if built.err.strip() and not shows_compiler:
            self.fail(node, "the compiler reports something the chapter does not show: "
                            f"{first_lines(built.err)}")
        self.check_reports(node, cases, built, tmp)
        if built.status != 0:
            if len(cases) > sum(c.opts.get("tool") == "compiler" for c in cases):
                self.fail(node, "does not compile, so it cannot have other output")
            return None
        for case in plain:
            res = self.start(node, tmp / "broken" / self.ch.slug, "prog", case)
            want = self.wanted_status(node, case)
            if res.trouble:
                self.fail(case, res.trouble)
            elif want not in ("any", res.status):
                self.fail(case, f"exit status is {res.status}, expected {want}")
            else:
                self.compare(case, self.pick(node, case, res, tmp, "broken"),
                             "varying-output" in node.opts)
        return None

    def check_reports(self, node, cases, built, tmp):
        """Output blocks with tool=: compiler messages and bug reports."""
        for case in cases:
            tool = case.opts.get("tool")
            if tool is None or (built.status != 0 and tool != "compiler"):
                continue
            if tool == "compiler":
                if not built.err.strip():
                    self.fail(case, "the compiler reports nothing for this program")
                else:
                    self.compare(case, built.err)
                continue
            extra, wrap = {"sanitizer": (SANITIZE, ()), "O2": (["-O2"], ()),
                           "tsan": (["-g", "-fsanitize=thread"], ()),
                           "valgrind": (["-g"], ("valgrind",))}[tool]
            if wrap and not lib.have(wrap[0]):
                self.skips.append(f"SKIPPED {self.ch.id} line {case.line}: needs {wrap[0]}")
                continue
            folder = self.copy(tmp, f"{tool}-{case.line}")
            res = self.build(node, folder, "prog", extra)
            if res.status != 0:
                self.fail(case, f"{tool} build failed: {first_lines(res.err)}")
                continue
            res = self.start(node, folder, "prog", case, wrap=wrap, slower=10)
            if res.trouble:
                self.fail(case, res.trouble)
            else:
                self.compare(case, res.out, "varying-output" in node.opts)

    def compare(self, block, got, varying=False):
        """Compare real output with an output block, or fill the block."""
        if not got.strip():
            return self.fail(block, "the program prints nothing, so remove this block")
        match = block.opts.get("match")
        if match and not re.search(match, got):
            return self.fail(block, f"expected text not found: {match}")
        shown = [line.rstrip() for line in got.rstrip().split("\n")]
        if "lines" in block.opts:
            m = re.fullmatch(r"(\d+)-(\d+)", str(block.opts["lines"]))
            if not m:
                return self.fail(block, "lines= must look like 1-6")
            low, high = int(m[1]), int(m[2])
            total, shown = len(shown), shown[low - 1:high]
            shown = (["[...]"] if low > 1 else []) + shown + (["[...]"] if high < total else [])
        if match and not re.search(match, "\n".join(shown)):
            where = next((i for i, s in enumerate(got.split("\n"), 1) if re.search(match, s)), "?")
            return self.fail(block, f"lines= leaves out the match, which is on line {where}")
        if not block.text.strip():
            return self.set_body(block, shown, BLANK)
        if match and not re.search(match, block.text):
            return self.set_body(block, shown, f"the text shown does not contain: {match}")
        if match or varying or lib.same_text(block.text, "\n".join(shown)):
            return None
        return self.set_body(block, shown, first_difference(block.text, "\n".join(shown)))

    # ---- exercises

    def check_task(self, task, tmp):
        """The solution is checked as a normal program. The starter must not pass yet."""
        solution = self.ch.solution(task)
        inside = [n for n in self.ch.walk(task.kids) if n.is_program]
        starter = next((n for n in inside if "starter" in n.opts), None)
        if solution is None:
            if starter:
                self.fail(task, "has a starter but no solution program")
            return
        cases = [c for c in self.ch.outputs(solution) if "tool" not in c.opts]
        if not cases and "not-tested" not in solution.opts:
            self.fail(task, "the solution needs an output block, or try.py cannot check it")
        if starter is None or not cases or "not-tested" in starter.opts:
            return
        folder = self.copy(tmp, "starter")
        if self.build(starter, folder, "prog", SANITIZE).status != 0:
            return
        for case in cases:
            # Give the starter the solution's arguments and input.
            opts = lib.run_opts(solution, case)
            probe = lib.Node("fence", case.line, opts=opts)
            res = self.start(starter, folder, "prog", probe)
            if res.trouble or res.status != self.wanted_status(solution, case) \
                    or not lib.same_text(res.out, case.text):
                return
        if any(not c.text.strip() for c in cases):
            return
        self.fail(starter, "the starter already passes the exercise")

    # ---- values from GDB

    def check_values(self, node, tmp):
        program = self.ch.program(node)
        folder = self.copy(tmp, "gdb")
        res = self.build(program, folder, "prog", ["-g", "-O0"])
        if res.status != 0:
            return self.fail(node, "the program does not compile")
        if node.name == "step-through":
            return self.fill_steps(node, program, folder)
        return self.fill_memory(node, program, folder)

    def gdb(self, node, program, folder, stops):
        """Stop at each (line, [expression]) in order. Returns [{expression: value}].

        Breakpoints are quick, but GDB sets only one for the condition of a loop. If they
        miss a stop, run again and walk there line by line."""
        try:
            return self.gdb_run(node, program, folder, stops, walk=False)
        except BookError:
            return self.gdb_run(node, program, folder, stops, walk=True)

    def gdb_run(self, node, program, folder, stops, walk):
        opts = lib.run_opts(program, node)
        (folder / "input.tmp").write_text(str(opts.get("input", "")))
        cmds = ["set confirm off", "set width 0", "set debuginfod enabled off",
                "set print symbol off", "set print repeats 200",
                f"set args {opts.get('args', '')} < input.tmp > output.tmp 2>&1"]
        if walk:
            (folder / "walk.tmp.py").write_text(WALK)
            cmds.append("source walk.tmp.py")
        for i, (line, names) in enumerate(stops):
            if walk and i:
                cmds.append(f"python walk({program.file!r}, {line})")
            else:
                cmds += [f"tbreak {program.file}:{line}", "continue" if i else "run"]
            cmds += [f"echo \\n@@stop {i}\\n", "frame"]
            for name in names:
                cmds += [f"echo \\n@@value {name}\\n", f"output {name}"]
            cmds.append("echo \\n@@end\\n")
        argv = ["gdb", "-nx", "-q", "-batch"]
        for cmd in cmds:
            argv += ["-ex", cmd]
        res = lib.run_plain([*argv, "./prog"], folder,
                            lib.clean_env(folder, opts.get("env", "")), limit=30)
        # Errors go to stderr, so a value that is missing here is simply not in scope.
        found = []
        for i, part in enumerate(re.split(r"\n@@stop \d+\n", res.out)[1:]):
            chunks = part.split("\n@@end\n")[0].split("\n@@value ")
            where = re.search(r"^#0 .*:(\d+)$", chunks[0], re.M)
            if not where or int(where[1]) != stops[i][0]:
                raise BookError(node.line, f"stop {i + 1}: the program never stops at line "
                                           f"{stops[i][0]}" + (f" (it stopped at {where[1]})"
                                                               if where else ""))
            values = {}
            for chunk in chunks[1:]:
                name, _, value = chunk.partition("\n")
                value = re.sub(r"^\(.*?\)\s+(?=0x)", "", value.strip())
                values[name] = value.replace("\n", " ") or "-"
            found.append(values)
        if len(found) != len(stops):
            raise BookError(node.line, f"GDB made {len(found)} of {len(stops)} stops")
        return found

    @staticmethod
    def agrees(old, new):
        """'?' stands for 'no value yet'. Addresses may differ between runs."""
        def tidy(text):
            return re.sub(r"0x[0-9a-f]+", "0x", text)
        return old == "?" or (old != "" and tidy(old) == tidy(new))

    def fill_steps(self, node, program, folder):
        rows, names = lib.parse_steps(node), lib.step_vars(node)
        real = self.gdb(node, program, folder, [(line, names) for line, _, _ in rows])
        body, problem = [], ""
        for (line, note, old), new in zip(rows, real):
            for name in names:
                if self.agrees(old.get(name, ""), new[name]):
                    new[name] = old[name]
                elif not problem:
                    problem = (f"at line {line}, {name} is {new[name]}, chapter has "
                               f"'{old[name]}'") if old.get(name) else BLANK
            values = " ; ".join(f"{name} = {new[name]}" for name in names)
            body.append(f"{line} | {note} | {values}")
        if problem:
            self.set_body(node, body, problem)

    def fill_memory(self, node, program, folder):
        stages = lib.parse_memory(node)

        def query(cell):
            if cell.group.isidentifier() and cell.group not in ("heap", "stack", "static"):
                return f"{cell.group}::{cell.name}"
            return cell.name
        stops = [(line, [e for c in cells for e in (f"&{query(c)}", query(c))])
                 for _, line, cells in stages]
        body, problem = list(node.body), ""
        for (_, line, cells), real in zip(stages, self.gdb(node, program, folder, stops)):
            for cell in cells:
                address, value = real[f"&{query(cell)}"].split(" ")[0], real[query(cell)]
                if address == "-":
                    raise BookError(node.line, f"{cell.name} does not exist at line {line}")
                if cell.target:
                    target = lib.find_cell(cells, cell.target)
                    if real[f"&{query(target)}"].split(" ")[0] != value.split(" ")[0]:
                        self.fail(node, f"{cell.name} does not point to {cell.target}")
                if self.agrees(cell.address, address) and self.agrees(cell.value, value):
                    continue
                problem = problem or (f"{cell.name} at line {line} is {value}"
                                      if cell.address and cell.value else BLANK)
                value = "?" if cell.value == "?" else value
                arrow = f" -> {cell.target}" if cell.target else ""
                body[cell.index] = f"{cell.name} | {address} | {value}{arrow}"
        if problem:
            self.set_body(node, body, problem)

    # ---- console blocks

    def check_console(self, blocks, tmp):
        """Blocks marked 'continue' share one shell with the block before them."""
        folder = self.copy(tmp, "console")
        script, commands = [], []
        for block in blocks:
            if "setup" in block.opts:
                script.append(f"{{ {block.opts['setup']}\n}} >/dev/null 2>&1 || echo '@@setup'")
            groups = []
            for line in block.body:
                if line.startswith("$ "):
                    groups.append(([line], []))
                elif not groups:
                    return self.fail(block, "a console block starts with '$ command'")
                elif line.startswith("> ") and not groups[-1][1]:
                    groups[-1][0].append(line)
                else:
                    groups[-1][1].append(line)
            commands.append((block, groups))
            for typed, _ in groups:
                script.append("\n".join(line[2:] for line in typed))
                script.append("__s=$?; echo '\x1e'; (exit $__s)")
        (tmp / "script.sh").write_text("\n".join(script) + "\n")
        limit = sum(float(b.opts.get("timeout", 20)) for b in blocks)
        res = lib.run_terminal(["bash", str(tmp / "script.sh")], folder,
                               lib.clean_env(folder), limit=limit, stdin=False)
        if res.trouble:
            return self.fail(blocks[0], res.trouble)
        if "@@setup" in res.out:
            return self.fail(blocks[0], "the setup= command failed")
        text = self.show(res.out, folder).replace(str(tmp / "script.sh"), "bash")
        outputs = iter(text.split("\x1e\n"))
        for block, groups in commands:
            body, problem = [], ""
            match = block.opts.get("match")
            loose = match or "varying-output" in block.opts
            got_all = ""
            for typed, shown in groups:
                got = next(outputs, "").rstrip("\n")
                got_all += got + "\n"
                body += typed + (got.split("\n") if got else [])
                old = "\n".join(shown)
                if not lib.same_text(old, got) and not problem:
                    if not loose or (got and not old.strip()):
                        problem = (f"'{typed[0]}': {first_difference(old, got)}" if old.strip()
                                   or not got else BLANK)
            if match and not re.search(match, got_all):
                self.fail(block, f"expected text not found: {match}")
            elif problem:
                self.set_body(block, body, problem)
        return None

    # ---- writing real values back

    def apply_edits(self):
        if not self.edits:
            return
        lines = list(self.ch.lines)
        for start in sorted(self.edits, reverse=True):
            node, body, _ = self.edits[start]
            lines[node.line:node.end - 1] = body
        self.ch.path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
        for start in sorted(self.edits):
            node, _, why = self.edits[start]
            was = "filled" if why == BLANK else "changed"
            print(f"{was} {self.ch.id} line {start} {node.name} "
                  f"{node.opts.get('for', '')}{'' if was == 'filled' else ': ' + why}")

    def report(self):
        for _, text in sorted(self.fails):
            print(text)
        for text in self.skips + self.untested:
            print(text)
        print(f"{'FAIL' if self.fails else 'OK'} {self.ch.slug}: {self.passed} passed, "
              f"{len(self.fails)} problems, {len(self.skips)} skipped, "
              f"{len(self.untested)} not tested")


def main():
    args = [a for a in sys.argv[1:] if a != "--fill"]
    if len(args) != 1 or args[0].startswith("-"):
        sys.exit(__doc__)
    paths = lib.find_chapters(args[0])
    if not paths:
        print(f"No chapter found for '{args[0]}'.")
        return 0 if args[0] == "all" else 1
    lib.set_limits()
    bad = False
    for path in paths:
        try:
            checker = Checker(path, "--fill" in sys.argv)
            checker.run()
        except BookError as err:
            print(f"FAIL {path.name} {err}")
            bad = True
            continue
        checker.report()
        bad = bad or bool(checker.fails)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
