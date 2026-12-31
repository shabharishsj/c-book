"""Shared by check.py, build.py and try.py: reads chapters and runs programs.

The block formats are described in ui-kit/KIT.md.
"""
import fcntl
import os
import pty
import re
import resource
import select
import shlex
import shutil
import signal
import struct
import subprocess
import tempfile
import termios
import threading
import time
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONTENT, CODE, HTML = ROOT / "content", ROOT / "code", ROOT / "html"
KIT, WORK = ROOT / "ui-kit", ROOT / "my-work"
SAMPLE, TMP = ROOT / "tools/sample", ROOT / "tools/tmp"
FREERTOS = ROOT / "FreeRTOS-LTS/FreeRTOS/FreeRTOS-Kernel"   # not part of the book, see 19-03

BOXES = {"mental-model", "tip", "fun-fact", "mistake", "under-the-hood", "in-firmware",
         "bug-story", "wondering", "goals", "summary", "hint", "solution",
         "exercise", "challenge", "project"}
TASKS = {"exercise": 10, "challenge": 20, "project": 50}   # box -> points
ACTIVITIES = {"quiz", "step-through", "memory-diagram", "find-bug", "reorder", "bits",
              "flow", "layers", "timeline", "memory-map"}
RUN_OPTS = {"args", "env", "input", "exit"}
C_OPTS = RUN_OPTS | {"file", "compiler", "std", "flags", "drop", "with", "needs", "part",
                     "build-only", "should-fail", "varying-output", "not-tested", "quiet",
                     "sanitize-off", "threads", "broken", "starter", "hidden", "timeout"}
OPTS = {
    "output": RUN_OPTS | {"for", "tool", "match", "lines", "stream", "predict"},
    "console": {"needs", "continue", "setup", "varying-output", "match", "not-tested",
                "timeout"},
    "quiz": set(), "bits": set(),
    "step-through": RUN_OPTS | {"for", "vars"},
    "memory-diagram": RUN_OPTS | {"for", "title"},
    "find-bug": {"for", "line"}, "reorder": {"for", "lines"},
    "flow": {"alt", "tree"}, "layers": {"alt"}, "timeline": {"alt"},
    "memory-map": {"alt", "key", "top", "bottom"},
}
OUTPUT_TOOLS = {"compiler", "sanitizer", "tsan", "valgrind", "O2"}
NEEDS_FOR = {"step-through", "find-bug", "reorder", "output"}


class BookError(Exception):
    """A mistake in a chapter file."""

    def __init__(self, line, text):
        super().__init__(f"line {line}: {text}")


# ---------------------------------------------------------------- reading chapters

@dataclass
class Node:
    kind: str                      # text, heading, fence or box
    line: int                      # first line, counted from 1
    end: int = 0                   # last line (closing fence or :::)
    name: str = ""                 # fence language or box type
    title: str = ""
    level: int = 0                 # heading level, or exercise number
    tier: str = "Core"
    opts: dict = field(default_factory=dict)
    body: list = field(default_factory=list)
    kids: list = field(default_factory=list)

    @property
    def text(self):
        return "\n".join(self.body)

    @property
    def file(self):
        return self.opts.get("file")

    @property
    def is_program(self):
        """A named .c or .cpp file that is built on its own."""
        return (self.kind == "fence" and self.name in ("c", "cpp") and bool(self.file)
                and not self.file.endswith((".h", ".hpp")) and "part" not in self.opts)


def unescape(value):
    table = {"n": "\n", "t": "\t", "\\": "\\"}
    return re.sub(r"\\([nt\\])", lambda m: table[m[1]], value)


def parse_opts(line, info):
    try:
        words = shlex.split(info)
    except ValueError as err:
        raise BookError(line, f"cannot read the options: {err}") from None
    name, opts = words[0], {}
    for word in words[1:]:
        key, eq, value = word.partition("=")
        opts[key] = unescape(value) if eq else True
    allowed = C_OPTS if name in ("c", "cpp") else OPTS.get(name, {"file"})
    for key in opts:
        if key not in allowed:
            raise BookError(line, f"unknown option '{key}' for a {name} block")
    for key in ("file", "for", "not-tested", "sanitize-off", "alt", "match"):
        if opts.get(key) in (True, ""):
            raise BookError(line, f"option '{key}' needs a value")
    if name in NEEDS_FOR and "for" not in opts:
        raise BookError(line, f"a {name} block needs for=FILE")
    if name in ("flow", "layers", "timeline", "memory-map") and "alt" not in opts:
        raise BookError(line, f"a {name} block needs alt=\"text description\"")
    if name == "output" and opts.get("tool") not in OUTPUT_TOOLS | {None}:
        raise BookError(line, f"unknown tool '{opts['tool']}'")
    if name == "output" and opts.get("tool") in ("sanitizer", "tsan", "valgrind") \
            and "match" not in opts:
        raise BookError(line, "this report changes on every run, so it needs match=...")
    file = opts.get("file")
    if file and (file.startswith("/") or ".." in Path(file).parts or "\\" in file):
        raise BookError(line, f"file name '{file}' must stay inside the chapter folder")
    return name, opts


class Chapter:
    def __init__(self, path):
        self.path = Path(path)
        self.slug = self.path.stem
        m = re.match(r"(\d\d-\d\d[a-z]?)-", self.slug)
        if not m:
            raise BookError(0, f"{self.path.name}: the name must look like 06-02-title.md")
        self.id = m[1]
        self.lines = self.path.read_text(encoding="utf-8").split("\n")
        self.nodes, self.title = self._parse()

    def _parse(self):
        root, stack, title = [], [], ""
        out, text = root, None
        i = 0
        while i < len(self.lines):
            line, no = self.lines[i], i + 1
            i += 1
            fence = re.match(r"(`{3,})([^`]*)$", line)
            box = re.match(r":::\s*([\w-]*)\s*(.*)$", line)
            head = re.match(r"(#{1,6})\s+(.*?)(?:\s+\[(Core|Deeper|Expert)\])?\s*$", line)
            if not (fence or box or head):
                if text is None:
                    text = Node("text", no)
                    out.append(text)
                text.body.append(line)
                continue
            text = None
            if fence:
                node = Node("fence", no)
                if fence[2].strip():
                    node.name, node.opts = parse_opts(no, fence[2].strip())
                while i < len(self.lines) and not re.match(fence[1] + r"`*\s*$", self.lines[i]):
                    node.body.append(self.lines[i])
                    i += 1
                if i == len(self.lines):
                    raise BookError(no, "this code fence is never closed")
                i += 1
                node.end = i
                out.append(node)
            elif head:
                node = Node("heading", no, no, title=head[2], level=len(head[1]))
                node.tier = head[3] or "Core"
                if node.level == 1 and not title:
                    title = node.title
                else:
                    out.append(node)
            elif box[1]:
                if box[1] not in BOXES:
                    raise BookError(no, f"unknown box type '{box[1]}'")
                node = Node("box", no, name=box[1], title=box[2].strip())
                if node.name in TASKS:
                    m = re.match(r"(\d+)\s+(.+)", node.title)
                    if not m:
                        raise BookError(no, f"write ::: {node.name} NUMBER Title")
                    node.level, node.title = int(m[1]), m[2]
                out.append(node)
                stack.append((node, out))
                out = node.kids
            else:
                if not stack:
                    raise BookError(no, "::: closes a box that was never opened")
                node, out = stack.pop()
                node.end = no
        if stack:
            raise BookError(stack[-1][0].line, "this box is never closed")
        if not title:
            raise BookError(1, "the chapter needs a '# Title' line")
        return root, title

    def walk(self, nodes=None):
        for node in self.nodes if nodes is None else nodes:
            yield node
            yield from self.walk(node.kids)

    def fences(self, *names):
        return [n for n in self.walk() if n.kind == "fence" and n.name in names]

    def files(self):
        """Every named file in the chapter: name -> node."""
        found = {}
        for n in self.walk():
            if n.kind == "fence" and n.file:
                if n.file in found:
                    raise BookError(n.line, f"{n.file} already exists in this chapter")
                found[n.file] = n
        return found

    def program(self, node):
        """The program that an output, step-through or other block belongs to."""
        found = self.files().get(node.opts["for"])
        if found is None:
            raise BookError(node.line, f"no block has file={node.opts['for']}")
        return found

    def tasks(self):
        """Exercises, challenges and projects: number -> box."""
        found = {}
        for n in self.walk():
            if n.kind == "box" and n.name in TASKS:
                if n.level in found:
                    raise BookError(n.line, f"number {n.level} is used twice")
                found[n.level] = n
        return found

    def solution(self, task):
        """The first program inside the task's solution box, or None."""
        for box in self.walk(task.kids):
            if box.kind == "box" and box.name == "solution":
                return next((n for n in self.walk(box.kids) if n.is_program), None)
        return None

    def outputs(self, program):
        return [n for n in self.fences("output") if n.opts["for"] == program.file]

    def extract(self, folder):
        for name, node in self.files().items():
            path = Path(folder) / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(node.text + "\n", encoding="utf-8", newline="\n")


def find_chapters(target):
    """'all', a chapter ID such as 06-02, or a path to a file or folder."""
    if target == "all":
        return sorted(CONTENT.glob("*.md"))
    path = Path(target)
    if path.is_dir():
        return sorted(path.glob("*.md"))
    if path.is_file():
        return [path]
    for folder in (CONTENT, SAMPLE):
        if found := sorted(folder.glob(f"{target}-*.md")):
            return found
    return []


# ---------------------------------------------------------------- activity data

def data_lines(node):
    return [(node.line + 1 + i, s.strip()) for i, s in enumerate(node.body) if s.strip()]


def parse_steps(node):
    """Rows of 'LINE | note | a = 1 ; b = 2' -> [(line, note, {name: value})]."""
    rows = []
    for no, text in data_lines(node):
        parts = [p.strip() for p in text.split("|", 2)]
        if not parts[0].isdigit():
            raise BookError(no, "a step looks like: LINE | note")
        values = {}
        if len(parts) == 3:
            for item in filter(None, parts[2].split(" ; ")):
                name, _, value = item.partition(" = ")
                values[name.strip()] = value.strip()
        rows.append((int(parts[0]), parts[1] if len(parts) > 1 else "", values))
    if not rows:
        raise BookError(node.line, "this step-through has no steps")
    return rows


def step_vars(node):
    return [v.strip() for v in str(node.opts.get("vars", "")).split(",") if v.strip()]


@dataclass
class Cell:
    name: str
    address: str
    value: str
    target: str
    group: str
    index: int                     # position in node.body


def parse_memory(node):
    """Stages of memory: [(caption, line or None, [Cell])]."""
    stages, group = [], ""
    for i, raw in enumerate(node.body):
        text, no = raw.strip(), node.line + 1 + i
        if not text:
            continue
        if text.startswith("#"):
            caption, _, line = text[1:].partition("|")
            line = line.strip()
            if "for" in node.opts and not line.isdigit():
                raise BookError(no, "a stage of a real program looks like: # Caption | LINE")
            stages.append((caption.strip(), int(line) if line else None, []))
            group = ""
        elif m := re.fullmatch(r"\[(.+)\]", text):
            group = m[1]
        else:
            parts = [p.strip() for p in text.split("|")]
            if len(parts) != 3 or not stages:
                raise BookError(no, "expected '# Caption' first, then: name | address | value")
            value, arrow, target = parts[2].partition("->")
            stages[-1][2].append(Cell(parts[0], parts[1], value.strip(),
                                      target.strip() if arrow else "", group, i))
    if not stages:
        raise BookError(node.line, "this memory diagram is empty")
    for _, _, cells in stages:
        for cell in cells:
            if cell.target and find_cell(cells, cell.target) is None:
                raise BookError(node.line, f"arrow to unknown name '{cell.target}'")
    return stages


def find_cell(cells, name):
    hits = [c for c in cells if name in (c.name, f"{c.group}.{c.name}")]
    return hits[0] if len(hits) == 1 else None


def parse_quiz(node):
    """[{q: [lines], options: [(is_right, text, feedback)], why: text}]"""
    questions = []
    for i, raw in enumerate(node.body):
        no = node.line + 1 + i
        if m := re.match(r"Q:\s*(.*)", raw):
            questions.append({"q": [m[1]], "options": [], "why": "", "line": no})
        elif not questions:
            if raw.strip():
                raise BookError(no, "a quiz starts with Q:")
        elif m := re.match(r"- \[([ x])\]\s*(.*)", raw):
            text, _, feedback = m[2].partition(" :: ")
            questions[-1]["options"].append((m[1] == "x", text, feedback))
        elif m := re.match(r"why:\s*(.*)", raw):
            questions[-1]["why"] = m[1]
        elif questions[-1]["why"]:
            questions[-1]["why"] += " " + raw.strip()
        else:
            questions[-1]["q"].append(raw)
    for q in questions:
        if sum(o[0] for o in q["options"]) != 1 or len(q["options"]) < 2 or not q["why"]:
            raise BookError(q["line"], "a question needs 2 or more options, exactly one "
                                       "[x], and a why: line")
    if not questions:
        raise BookError(node.line, "this quiz has no questions")
    return questions


def parse_flow(node):
    """Rows of boxes [[(arrow label, box text)]], and {box text: "good" or "bad"}."""
    rows, kinds = [], {}

    def box(text):
        m = re.fullmatch(r"(.+?)\s+\[(good|bad)\]", text.strip())
        if m:
            kinds[m[1]] = m[2]
        return m[1] if m else text.strip()
    for _, text in data_lines(node):
        parts = re.split(r"\s+-(?:([^->]*(?<!\s))-)?>\s+", text)
        rows.append([("", box(parts[0]))]
                    + [(p or "", box(t)) for p, t in zip(parts[1::2], parts[2::2])])
    return rows, kinds


def parse_layers(node):
    return [[p.strip() for p in re.split(r"(?<!\\)\|", text)] for _, text in data_lines(node)]


def parse_memory_map(node):
    """Rows of (kind, title, note, values, code), from high to low addresses."""
    rows = []
    for no, text in data_lines(node):
        parts = [p.strip() for p in text.split("|")]
        if not re.fullmatch("stack( grows)?|heap( grows)?|free|static", parts[0]) or not 2 <= len(parts) <= 5:
            raise BookError(no, "a row looks like: stack grows | title | note | x = 5; p | int x")
        rows.append(parts + [""] * (5 - len(parts)))
    if not rows:
        raise BookError(node.line, "this memory map is empty")
    return rows


def parse_timeline(node):
    """(unit, end, [(lane, [(start, stop, label)])])"""
    unit, lanes = "", []
    for no, text in data_lines(node):
        if text.startswith("unit:"):
            unit = text[5:].strip()
            continue
        lane, _, rest = text.partition("|")
        spans = []
        for part in rest.split(","):
            m = re.fullmatch(r"([\d.]+)-([\d.]+)\s+(.+)", part.strip())
            if not m or float(m[1]) >= float(m[2]):
                raise BookError(no, "a lane looks like: main | 0-4 work, 6-9 work")
            spans.append((float(m[1]), float(m[2]), m[3]))
        lanes.append((lane.strip(), spans))
    if not lanes:
        raise BookError(node.line, "this timeline is empty")
    return unit, max(s[1] for _, spans in lanes for s in spans), lanes


def parse_bits(node):
    """Keys: prompt, width (8, 16 or 32), value, mask, goal, names (highest bit first)."""
    data = {"width": "8", "value": "0"}
    for no, text in data_lines(node):
        key, colon, value = text.partition(":")
        if not colon or key not in ("prompt", "width", "value", "mask", "goal", "names"):
            raise BookError(no, "expected prompt:, width:, value:, mask:, goal: or names:")
        data[key] = value.strip()
    try:
        width = int(data["width"])
        fits = all(0 <= int(data[k], 0) < 1 << width
                   for k in ("value", "mask", "goal") if k in data)
    except ValueError:
        raise BookError(node.line, "bits values must be numbers, such as 0x2C") from None
    if width not in (8, 16, 32) or not fits:
        raise BookError(node.line, "width must be 8, 16 or 32 and every value must fit")
    if "names" in data and len(data["names"].split()) != width:
        raise BookError(node.line, "names: needs one name per bit")
    return data


def parse_find_bug(node, source):
    """{line: explanation} from 'line N: text' rows, plus the right line number."""
    notes = {}
    for no, text in data_lines(node):
        m = re.match(r"line (\d+):\s*(.+)", text)
        if not m:
            raise BookError(no, "expected: line 7: explanation")
        notes[int(m[1])] = m[2]
    right = str(node.opts.get("line", ""))
    if not right.isdigit() or int(right) not in notes or int(right) > len(source.body):
        raise BookError(node.line, "find-bug needs line=N and a matching 'line N:' row")
    return int(right), notes


def line_range(node, source):
    m = re.fullmatch(r"(\d+)-(\d+)", str(node.opts.get("lines", "")))
    if not m or not 1 <= int(m[1]) < int(m[2]) <= len(source.body):
        raise BookError(node.line, "lines= must look like 4-9 and fit the program")
    return int(m[1]), int(m[2])


def validate(chapter):
    """Read every block once, so that mistakes show up before anything runs."""
    chapter.tasks()
    readers = {"quiz": parse_quiz, "flow": parse_flow, "layers": parse_layers,
               "timeline": parse_timeline, "memory-map": parse_memory_map, "bits": parse_bits,
               "step-through": parse_steps, "memory-diagram": parse_memory}
    for n in chapter.walk():
        if n.kind != "fence":
            continue
        source = chapter.program(n) if "for" in n.opts else None
        if n.name in readers:
            readers[n.name](n)
        elif n.name == "find-bug":
            parse_find_bug(n, source)
        elif n.name == "reorder":
            line_range(n, source)
        elif n.name in ("c", "cpp") and not n.file and re.search(r"\bmain\s*\(", n.text):
            raise BookError(n.line, "a complete program needs file=NAME")
        for name in str(n.opts.get("with", "")).split():
            if name not in chapter.files():
                raise BookError(n.line, f"with= names {name}, which is not in the chapter")


# ---------------------------------------------------------------- running programs

@dataclass
class Result:
    out: str = ""
    status: object = 0             # a number, or a name such as "SIGSEGV"
    trouble: str = ""              # "endless loop?" or "too much output"
    err: str = ""                  # only filled when the streams are kept apart


OUTPUT_LIMIT = 200_000

# A new process briefly inherits every file that is open here. If another thread is just
# copying a program, Linux then refuses to run the copy: "Text file busy". So never do both.
START_OR_COPY = threading.Lock()


def start_process(argv, **options):
    with START_OR_COPY:                                         # returns after the exec
        return subprocess.Popen(argv, start_new_session=True, **options)


def copy_folder(source, target):
    with START_OR_COPY:
        shutil.copytree(source, target)


def set_limits():
    """Inherited by every program we start. Memory is not limited: ASan needs a lot."""
    # no core dumps, but a chapter may switch them on with ulimit -c
    resource.setrlimit(resource.RLIMIT_CORE, (0, resource.getrlimit(resource.RLIMIT_CORE)[1]))
    resource.setrlimit(resource.RLIMIT_FSIZE, (64 << 20, 64 << 20))


def clean_env(cwd, extra=""):
    env = {"PATH": os.environ.get("PATH", "/usr/bin:/bin"), "HOME": str(cwd),
           "LANG": "C.UTF-8", "LC_ALL": "C.UTF-8", "TERM": "dumb", "TZ": "UTC",
           "SHELL": "/bin/sh", "PAGER": "cat", "GIT_PAGER": "cat",
           "FREERTOS": str(FREERTOS),
           "ASAN_OPTIONS": "allocator_may_return_null=1:color=never",
           "UBSAN_OPTIONS": "color=never", "TSAN_OPTIONS": "color=never"}
    env.update(w.split("=", 1) for w in shlex.split(str(extra or "")) if "=" in w)
    return env


def kill_group(proc):
    try:
        os.killpg(proc.pid, signal.SIGKILL)
    except ProcessLookupError:
        pass


def status_name(code):
    return signal.Signals(-code).name if code < 0 else code


def waiting_for_input(pid, slave):
    """True if the program has read all input so far and is blocked, waiting for more."""
    unread = struct.unpack("i", fcntl.ioctl(slave, termios.FIONREAD, b"\0" * 4))[0]
    if unread:
        return False
    try:
        call = Path(f"/proc/{pid}/syscall").read_text().split()
        return call[0] in ("0", "63") and call[1] == "0x0"      # read(0, ...)
    except (OSError, IndexError):
        pass
    try:                                                        # less exact fallback
        return Path(f"/proc/{pid}/stat").read_text().rpartition(")")[2].split()[0] == "S"
    except OSError:
        return False


def run_terminal(argv, cwd, env, typed="", limit=5.0, stdin=True):
    """Run a program in a pretend terminal, typing one line whenever it waits for input.

    The result is what a person would see, including the typed lines.
    """
    master, slave = pty.openpty()
    mode = termios.tcgetattr(slave)
    mode[1] &= ~termios.ONLCR                                   # keep plain \n endings
    termios.tcsetattr(slave, termios.TCSANOW, mode)
    fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
    to_type = [line + "\n" for line in typed.removesuffix("\n").split("\n")] if typed else []
    data, trouble = bytearray(), ""
    try:
        proc = start_process(argv, cwd=cwd, env=env, stdout=slave, stderr=slave,
                             stdin=slave if stdin else subprocess.DEVNULL)
        deadline = time.monotonic() + limit
        while True:
            ended = proc.poll() is not None
            if select.select([master], [], [], 0.01)[0]:
                data += os.read(master, 65536)
                if len(data) > OUTPUT_LIMIT:
                    trouble = "printing without end (endless loop?)"
                    break
            elif ended:
                break
            elif stdin and waiting_for_input(proc.pid, slave):
                os.write(master, (to_type.pop(0) if to_type else "\x04").encode())
            if time.monotonic() > deadline:
                trouble = f"still running after {limit:g} seconds (endless loop?)"
                break
        kill_group(proc)
        status = status_name(proc.wait())
    finally:
        os.close(master)
        os.close(slave)
    return Result(data.decode("utf-8", "replace"), status, trouble)


def run_plain(argv, cwd, env, typed="", limit=60.0):
    """Run a program with its two output streams kept apart (used for compilers too)."""
    with tempfile.TemporaryFile() as out, tempfile.TemporaryFile() as err, \
            tempfile.TemporaryFile() as inp:
        inp.write(typed.encode())
        inp.seek(0)
        proc = start_process(argv, cwd=cwd, env=env, stdin=inp, stdout=out, stderr=err)
        trouble = ""
        try:
            proc.wait(limit)
        except subprocess.TimeoutExpired:
            trouble = f"still running after {limit:g} seconds (endless loop?)"
        kill_group(proc)
        status = status_name(proc.wait())
        texts = []
        for stream in (out, err):
            stream.seek(0)
            texts.append(stream.read(OUTPUT_LIMIT).decode("utf-8", "replace"))
    return Result(texts[0], status, trouble, texts[1])


# ---------------------------------------------------------------- building programs

def compiler_of(node):
    return node.opts.get("compiler") or ("g++" if node.name == "cpp" else "gcc")


def build_command(node, sources, out, extra=()):
    """The compiler command for a program block. extra: flags such as -O2."""
    cc = compiler_of(node)
    std = node.opts.get("std") or ("c++17" if cc == "g++" else "c17")
    flags = [f"-std={std}", "-Wall", "-Wextra", "-Wpedantic"]
    dropped = str(node.opts.get("drop", "")).split()
    own = shlex.split(str(node.opts.get("flags", "")))
    if cc.startswith("arm-"):
        flags += ["-mcpu=cortex-m3", "-mthumb"]
        if not any(f.startswith("-T") for f in own):
            own.append("-c")
    libs = [f for f in own if f.startswith("-l")]
    flags = [f for f in flags if f not in dropped] + [f for f in own if f not in libs]
    return [cc, *flags, *extra, *sources, "-o", out, *libs]


def program_sources(node):
    return [node.file] + str(node.opts.get("with", "")).split()


def program_name(node):
    return Path(node.file).stem


def same_text(a, b):
    """Compare without spaces at line ends, and allow for random temporary names."""
    def tidy(text):
        text = re.sub(r"/tmp/cc\w{6}", "/tmp/ccXXXXXX", text)
        return "\n".join(line.rstrip() for line in text.split("\n")).rstrip("\n")
    return tidy(a) == tidy(b)


def run_opts(program, case=None):
    """Run options of a program, with any overrides from one output block."""
    opts = {k: v for k, v in program.opts.items() if k in RUN_OPTS}
    if case is not None:
        opts.update({k: v for k, v in case.opts.items() if k in RUN_OPTS})
    return opts


def have(tool):
    if tool == "FreeRTOS":              # its source, not a program
        return (FREERTOS / "tasks.c").exists()
    return shutil.which(tool) is not None
