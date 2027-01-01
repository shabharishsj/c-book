#!/usr/bin/env python3
"""Build the website from content/ into html/.

  python3 tools/build.py                      build the whole site
  python3 tools/build.py --reader-view 06-02  save tools/tmp/reader-view.md for the newbie
  python3 tools/build.py --sample             build tools/sample/ into tools/tmp/html/

Needs the Markdown library mistune in tools/.venv (see ui-kit/KIT.md).
"""
import base64
import json
import random
import re
import shutil
import sys
from collections import Counter
from html import escape, unescape
from pathlib import Path

import booklib as lib
import diagrams
from booklib import BookError

sys.path[:0] = [str(p) for p in (lib.ROOT / "tools/.venv").glob("lib/python*/site-packages")]
try:
    import mistune
except ImportError:
    sys.exit("Missing library. Run this in WSL, in the book folder:\n"
             "  python3 -m venv tools/.venv && tools/.venv/bin/pip install mistune")

markdown = mistune.create_markdown(escape=True, plugins=["table", "strikethrough"])
plain_codespan = markdown.renderer.codespan


def codespan(text):
    """Short code in a sentence stays on one line. Longer code may wrap, for phones."""
    text = text.replace("\\|", "|")               # a | inside a table has to be written \|
    html = plain_codespan(text)
    return html.replace("<code>", '<code class="whole">', 1) if len(text) <= 24 else html


markdown.renderer.codespan = codespan

LABELS = {                                          # box -> (icon as an SVG path, label)
    "mental-model": ("M12 4l9 5-9 5-9-5zM3 14l9 5 9-5", "Mental model"),
    "tip": ("M9 18h6M10 21h4M12 3a6 6 0 0 0-4 10.5c.8.8 1 1.5 1 2.5h6c0-1 .2-1.7 1-2.5A6 6 0 0 0"
            " 12 3z", "Tip"),
    "fun-fact": ("M12 3l2 7 7 2-7 2-2 7-2-7-7-2 7-2z", "Fun fact"),
    "mistake": ("M12 4l9 16H3zM12 10v4M12 17v.01", "Common mistake"),
    "under-the-hood": ("M11 4a7 7 0 1 0 0 14 7 7 0 0 0 0-14zM16 16l5 5", "Under the hood"),
    "in-firmware": ("M7 7h10v10H7zM10 3v4M14 3v4M10 17v4M14 17v4M3 10h4M3 14h4M17 10h4M17 14h4",
                    "In firmware"),
    "bug-story": ("M8 9a4 4 0 0 1 8 0v6a4 4 0 0 1-8 0zM8 12H4M20 12h-4M8 16l-3 3M16 16l3 3M8 8L5 5"
                  "M16 8l3-3M8 12h8", "A real bug"),
    "wondering": ("M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8"
                  "-1 1.7M12 17v.01", "You may be wondering"),
    "goals": ("M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8z",
              "In this chapter"),
    "summary": ("M7 3h10v18l-5-4-5 4z", "Summary"),
    "exercise": ("M4 20l1-5L16 4l4 4L9 19z", "Exercise"),
    "challenge": ("M5 21V4h13l-3 4 3 4H5", "Challenge"),
    "project": ("M4 8l8-4 8 4v8l-8 4-8-4zM4 8l8 4 8-4M12 12v8", "Project"),
}
TOOL_LABELS = {"compiler": "Compiler message", "sanitizer": "Sanitizer report",
               "tsan": "ThreadSanitizer report", "valgrind": "Valgrind report",
               "O2": "Output when built with -O2"}
AREAS = {"heap": "heap", "static": "static"}       # any other group is on the stack
C_WORDS = set("""auto break case char const continue default do double else enum extern float for
goto if inline int long register restrict return short signed sizeof static struct switch typedef
union unsigned void volatile while _Alignas _Alignof _Atomic _Bool _Generic _Noreturn
_Static_assert _Thread_local bool true false nullptr constexpr typeof alignas alignof
static_assert thread_local class namespace template public private using new delete""".split())
TOKENS = re.compile(r"""(?P<com>/\*.*?\*/|//[^\n]*)|(?P<pre>^[ \t]*\#[ \t]*\w+)"""
                    r"""|(?P<str>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|(?<=include)\s*<[^>\n]+>)"""
                    r"""|(?P<num>\b(?:0[xXbB][\da-fA-F']+|\d[\d.']*(?:[eE][+-]?\d+)?)[uUlLfF]*\b)"""
                    r"""|(?P<word>[A-Za-z_]\w*)""", re.S | re.M)
OTHER = re.compile(r"""(?P<com>\#[^\n]*)|(?P<str>"(?:\\.|[^"\\\n])*")""")


def md(text):
    return markdown(text)


def inline(text):
    return re.sub(r"^<p>|</p>\s*$", "", markdown(text).strip())


def highlight(lang, text):
    """HTML with syntax colours, as one string per line."""
    is_c = lang in ("c", "cpp")
    out, last = [], 0
    for m in (TOKENS if is_c else OTHER).finditer(text):
        out.append(escape(text[last:m.start()]))
        kind, piece, last = m.lastgroup, m[0], m.end()
        if kind == "word":
            kind = "key" if piece in C_WORDS else "fn" if text[last:last + 1] == "(" else ""
        parts = [f'<span class="t-{kind}">{escape(p)}</span>' if kind and p else escape(p)
                 for p in piece.split("\n")]
        out.append("\n".join(parts))
    out.append(escape(text[last:]))
    return "".join(out).split("\n")


def code_lines(node, first=1, last=None):
    lines = highlight(node.name, node.text)[first - 1:last]
    return "".join(f'<span class="ln" data-n="{first + i}">{line or " "}\n</span>'
                   for i, line in enumerate(lines))


class Page:
    def __init__(self, chapter, book):
        self.ch, self.book, self.count = chapter, book, 0
        self.ids = {"main", "side", "menu", "core", "theme", "progress", "toc", "rail", "tasks"}

    def uid(self, prefix):
        self.count += 1
        return f"{prefix}{self.count}"

    def heading(self, n):
        """A heading with its own id, so that the "On this page" list can link to it."""
        slug = re.sub(r"\W+", "-", n.title.lower()).strip("-")
        while slug in self.ids:
            slug += "-again"
        self.ids.add(slug)
        return f'<h{n.level} id="{slug}">{inline(n.title)}</h{n.level}>'

    def nodes(self, nodes):
        """Render nodes. A [Deeper] or [Expert] heading folds away everything under it."""
        out, i = [], 0
        while i < len(nodes):
            n = nodes[i]
            i += 1
            if n.kind == "heading" and n.tier != "Core":
                start = i
                while i < len(nodes) and not (nodes[i].kind == "heading"
                                              and nodes[i].level <= n.level):
                    i += 1
                out.append(f'<details class="tier tier-{n.tier.lower()}"><summary>'
                           f'{self.heading(n)}'
                           f'<span class="tag">{n.tier}</span></summary>'
                           f'{self.nodes(nodes[start:i])}</details>')
            elif n.kind == "heading":
                out.append(self.heading(n))
            elif n.kind == "text":
                out.append(self.links(md(n.text)))
            elif n.kind == "box":
                out.append(self.box(n))
            else:
                html, outputs = self.fence(n), []
                while n.is_program and html and i < len(nodes):
                    # A program and the outputs right below it may stand side by side.
                    after = nodes[i]
                    if after.kind == "fence" and after.name == "output" \
                            and after.opts["for"] == n.file:
                        outputs.append(self.fence(after))
                    elif after.kind != "text" or after.text.strip():
                        break
                    i += 1
                if outputs:
                    html = (f'<div class="pair"><div>{html}<div class="outs">{"".join(outputs)}'
                            f'</div></div></div>')
                out.append(html)
        return "\n".join(out)

    def links(self, html):
        """Chapter links end in .md in the source. Chapters not written yet get no link."""
        def fix(m):
            slug = m[1]
            if slug not in self.book.titles:
                raise BookError(0, f"link to unknown chapter {slug}.md")
            if slug in self.book.written:
                return f'<a href="{slug}.html{m[2] or ""}">{m[3]}</a>'
            return f'<span class="soon" title="This chapter is not written yet">{m[3]}</span>'
        return re.sub(r'<a href="(\d\d-[\w-]+)\.md(#[\w-]+)?">(.*?)</a>', fix, html, flags=re.S)

    # ---- boxes

    def box(self, n):
        inside = self.nodes(n.kids)
        if n.name in ("hint", "solution"):
            label = "Hint" if n.name == "hint" else "Solution"
            title = f": {inline(n.title)}" if n.title else ""
            return (f'<details class="{n.name}"><summary>{label}{title}</summary>'
                    f'{inside}</details>')
        icon, label = LABELS[n.name]
        if n.name in lib.TASKS:
            return self.task(n, icon, label, inside)
        title = f' <span class="box-title">{inline(n.title)}</span>' if n.title else ""
        return (f'<section class="box box-{n.name}"><p class="box-head">'
                f'<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="{icon}"/></svg> {label}{title}</p>'
                f'{inside}</section>')

    def task(self, n, icon, label, inside):
        points, solution = lib.TASKS[n.name], self.ch.solution(n)
        foot = ""
        if solution is not None and "not-tested" not in solution.opts:
            name = f"ex{n.level}{Path(solution.file).suffix}"
            command = f"python3 tools/try.py {self.ch.id} {n.level}"
            foot = (f'<p>Save your program as <code>my-work/{self.ch.id}/{name}</code>, then run '
                    f'this in the book folder:</p>{self.command(command)}'
                    f'<label class="tick"><input type="checkbox" data-task="{self.ch.id}#{n.level}"'
                    f' data-points="{points}" data-kind="{n.name}"> My program passed '
                    f'<span class="points">+{points} points</span></label>')
        return (f'<section class="box box-{n.name}" id="ex{n.level}"><h3 class="box-head">'
                f'<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="{icon}"/></svg> {label} {n.level} '
                f'<span class="box-title">{inline(n.title)}</span></h3>{inside}{foot}</section>')

    def command(self, text):
        return (f'<div class="cmd"><code>{escape(text)}</code>'
                f'<button type="button" class="copy" data-copy="{escape(text)}">Copy</button></div>')

    # ---- fences

    def fence(self, n):
        method = {"output": self.output, "console": self.console, "quiz": self.quiz,
                  "step-through": self.steps, "memory-diagram": self.memory,
                  "find-bug": self.find_bug, "reorder": self.reorder, "bits": self.bits,
                  "flow": self.flow, "layers": self.layers, "timeline": self.timeline,
                  "memory-map": self.memory_map}
        return method.get(n.name, self.code)(n)

    def code(self, n):
        o = n.opts
        if "hidden" in o:
            return ""
        flags = ""
        if "broken" in o or "should-fail" in o:
            flags += '<span class="flag flag-bad">BROKEN - do not copy</span>'
        if "starter" in o:
            flags += '<span class="flag">Starter file</span>'
        if "not-tested" in o:
            flags += f'<span class="flag flag-bad">NOT TESTED: {escape(o["not-tested"])}</span>'
        name = f'<span class="file">{escape(n.file)}</span>' if n.file else ""
        build = ""
        if n.is_program and "should-fail" not in o:
            out = lib.program_name(n)
            command = " ".join(lib.build_command(n, lib.program_sources(n), out))
            run = "" if "build-only" in o or lib.compiler_of(n).startswith("arm-") \
                else f"./{out} {o.get('args', '')}".rstrip()
            build = ('<details class="how"><summary>How to build and run it</summary>'
                     f'{self.command(command)}{self.command(run) if run else ""}</details>')
        bad = " is-bad" if "broken" in o or "should-fail" in o else ""
        return (f'<figure class="code{bad}"><figcaption>{name}{flags}'
                f'<button type="button" class="copy">Copy</button></figcaption>'
                f'<pre tabindex="0"><code>{code_lines(n)}</code></pre>{build}</figure>')

    def output(self, n):
        o, program = n.opts, self.ch.program(n)
        opts = lib.run_opts(program, n)
        notes = []
        if opts.get("args"):
            notes.append(f"run as ./{lib.program_name(program)} {opts['args']}")
        if str(opts.get("exit", "0")) not in ("0", "any"):
            notes.append(f"exit status {opts['exit']}")
        if "varying-output" in program.opts:
            notes.append("yours may differ")
        label = TOOL_LABELS.get(o.get("tool"), "Error output" if o.get("stream") == "stderr"
                                else "Output")
        note = f' <span class="note">({escape("; ".join(notes))})</span>' if notes else ""
        body = escape(n.text) or "(not filled in yet)"
        panel = (f'<figure class="term"><figcaption>{label}{note}</figcaption>'
                 f'<pre tabindex="0"><samp>{body}</samp></pre></figure>')
        if "predict" not in o:
            return panel
        uid, given = self.uid("p"), ""
        if opts.get("input"):
            typed = ", then ".join(f"<code>{escape(s)}</code>" for s in opts["input"].splitlines())
            given = f'<p class="note">Suppose that the user types {typed}.</p>'
        if opts.get("args"):
            given += (f'<p class="note">Suppose that you start it with <code>'
                      f'./{lib.program_name(program)} {escape(opts["args"])}</code>.</p>')
        return (f'<section class="activity predict"><p class="act-head">Predict the output</p>{given}'
                f'<label for="{uid}">Type what you think this program prints, then compare.</label>'
                f'<textarea id="{uid}" rows="3" spellcheck="false"></textarea>'
                f'<button type="button" class="btn">Compare</button>'
                f'<p class="verdict" role="status"></p><details><summary>Show the recorded output'
                f'</summary>{panel}</details></section>')

    def console(self, n):
        rows, typing = [], False
        for line in n.body:
            typing = line.startswith("$ ") or (typing and line.startswith("> "))
            rows.append(f"<kbd>{escape(line)}</kbd>" if typing else escape(line))
        note = ' <span class="note">(yours may differ)</span>' if "varying-output" in n.opts else ""
        if "not-tested" in n.opts:
            note = f' <span class="flag flag-bad">NOT TESTED: {escape(n.opts["not-tested"])}</span>'
        body = "\n".join(rows)
        return (f'<figure class="term"><figcaption>Terminal{note}</figcaption>'
                f'<pre tabindex="0"><samp>{body}</samp></pre></figure>')

    def quiz(self, n):
        out = []
        for q in lib.parse_quiz(n):
            uid = self.uid("q")
            options = "".join(
                f'<label class="opt" data-ok="{int(ok)}"><input type="radio" name="{uid}"> '
                f'<span>{inline(text)}</span>'
                f'<span class="fb" hidden>{inline(fb) if fb else ""}</span></label>'
                for ok, text, fb in q["options"])
            out.append(f'<fieldset class="activity quiz"><legend>Quick question</legend>'
                       f'{md(chr(10).join(q["q"]))}{options}'
                       f'<button type="button" class="btn" disabled>Check</button>'
                       f'<div class="verdict" role="status"></div>'
                       f'<details class="why"><summary>Explanation</summary>'
                       f'<p>{inline(q["why"])}</p></details></fieldset>')
        return "\n".join(out)

    def steps(self, n):
        program, names, rows = self.ch.program(n), lib.step_vars(n), lib.parse_steps(n)

        def label(name):
            func, _, var = name.rpartition("::")
            return f"<code>{escape(var)}</code>" + (f" in {escape(func)}" if func else "")
        head = "".join(f"<th>{label(v)}</th>" for v in names)
        body = "".join(
            f'<tr data-line="{line}"><td>{line}</td>'
            + "".join(f"<td>{escape(values.get(v, ''))}</td>" for v in names)
            + f"<td>{inline(note)}</td></tr>" for line, note, values in rows)
        return (f'<section class="activity steps"><p class="act-head">Step through '
                f'<span class="file">{escape(program.file)}</span></p>'
                f'<p class="note">The marked line is about to run. The values were recorded from '
                f'a real run.</p><div class="steps-grid"><pre tabindex="0"><code>'
                f'{code_lines(program)}</code></pre><div class="steps-side">'
                f'<table><thead><tr><th>Line</th>{head}<th>What happens</th></tr></thead>'
                f'<tbody>{body}</tbody></table></div></div></section>')

    def memory(self, n):
        stages = []
        for number, (caption, _, cells) in enumerate(lib.parse_memory(n)):
            groups = []
            for cell in cells:
                if not groups or groups[-1][0] != cell.group:
                    groups.append((cell.group, []))
                goal = lib.find_cell(cells, cell.target) if cell.target else None
                target = f' data-to="{goal.index}"' if goal else ""
                arrow = f' <span class="to">→ {escape(cell.target)}</span>' if goal else ""
                groups[-1][1].append(
                    f'<tr data-id="{cell.index}"{target}><th scope="row">{escape(cell.name)}</th>'
                    f'<td class="addr">{escape(cell.address)}</td>'
                    f'<td class="val">{escape(cell.value)}{arrow}</td></tr>')
            tables = "".join(
                f'<table class="{AREAS.get(name, "stack" if name else "static")}">'
                f'<caption>{escape(name) or "Memory"}</caption><thead><tr><th>Name</th>'
                f'<th>Address</th><th>Value</th></tr></thead><tbody>{"".join(rows)}</tbody></table>'
                for name, rows in groups)
            stages.append(f'<div class="stage" data-stage="{number}"><p class="stage-cap">'
                          f'{inline(caption)}</p><div class="mem">{tables}</div></div>')
        note = ("Addresses from one real run. Yours will differ." if "for" in n.opts
                else "The addresses are made up, to keep them short.")
        return (f'<figure class="activity memory"><figcaption class="act-head">'
                f'{escape(str(n.opts.get("title", "Memory")))}</figcaption>'
                f'{"".join(stages)}<p class="note">{note}</p></figure>')

    def find_bug(self, n):
        program = self.ch.program(n)
        right, notes = lib.parse_find_bug(n, program)
        found = {k: inline(v) for k, v in notes.items()}
        lines = "".join(f'<li><button type="button" data-n="{i}"><code>{line or " "}</code>'
                        f'</button></li>'
                        for i, line in enumerate(highlight(program.name, program.text), 1))
        return (f'<section class="activity find-bug" data-right="{right}" '
                f'data-notes="{escape(json.dumps(found))}"><p class="act-head">Find the bug</p>'
                f'<p>Choose the line where things go wrong. '
                f'<span class="flag flag-bad">BROKEN - do not copy</span></p>'
                f'<ol class="lines">{lines}</ol><p class="verdict" role="status"></p>'
                f'<details class="why"><summary>Show the answer</summary>'
                f'<p>Line {right}: {found[right]}</p></details></section>')

    def reorder(self, n):
        program = self.ch.program(n)
        first, last = lib.line_range(n, program)
        shown = highlight(program.name, program.text)[first - 1:last]
        items = "".join(
            f'<li data-pos="{pos}"><code>{shown[pos]}</code>'
            f'<span class="move"><button type="button" aria-label="Move line up">↑</button>'
            f'<button type="button" aria-label="Move line down">↓</button></span></li>'
            for pos in shuffled(len(shown), self.ch.id + program.file))
        return (f'<section class="activity reorder"><p class="act-head">Put the lines in order</p>'
                f'{md(n.text)}<ol>{items}</ol><button type="button" class="btn">Check</button>'
                f'<p class="verdict" role="status"></p></section>')

    def bits(self, n):
        data = lib.parse_bits(n)
        prompt = data.pop("prompt", "Click a bit to flip it.")
        numbers = {k: (v if k == "names" else int(v, 0)) for k, v in data.items()}
        return (f'<section class="activity bits" data-bits="{escape(json.dumps(numbers))}">'
                f'<p class="act-head">Bit playground</p><p>{inline(prompt)}</p>'
                f'<div class="bits-ui"><p class="note">This activity needs JavaScript.</p></div>'
                f'</section>')

    # ---- diagrams

    def diagram(self, n, kind, inside):
        return (f'<figure class="diagram {kind}" role="img" aria-label="{escape(n.opts["alt"])}">'
                f'<div aria-hidden="true">{inside}</div></figure>')

    def flow(self, n):
        rows, kinds = lib.parse_flow(n)
        return self.diagram(n, "flow", diagrams.Flow(n.line, rows, kinds, inline, "tree" in n.opts).html())

    def layers(self, n):
        return self.diagram(n, "layers", diagrams.layers(lib.parse_layers(n), inline))

    def timeline(self, n):
        return self.diagram(n, "timeline", diagrams.timeline(*lib.parse_timeline(n)))

    def memory_map(self, n):
        inside = diagrams.memory_map(lib.parse_memory_map(n), n.opts, inline)
        return self.diagram(n, "memory-map", inside)


def shuffled(count, seed):
    """Positions in a well-mixed order, the same on every build. The first is never right."""
    order = list(range(count))
    rng = random.Random(seed)
    while order[0] == 0 or sum(i == p for i, p in enumerate(order)) > count // 3:
        rng.shuffle(order)
    return order


def table(_renderer, text):
    """A table of the text. Columns with only short cells get the class "k": they never break,
    so that the long ones do the wrapping. The sizes are estimates in pixels."""
    rows = re.findall(r"<tr>(.*?)</tr>", text, re.S)
    cells = [re.findall(r"<t[hd][^>]*>(.*?)</t[hd]>", row, re.S) for row in rows]
    widths = [max(len(text_of(row[i])) * 8 + 36 for row in cells if i < len(row))
              for i in range(max(map(len, cells)))]
    short, room = set(), 660 - 170 * len(widths)          # what the others need at least
    for i in sorted(range(len(widths)), key=widths.__getitem__):
        room += 170 - widths[i]
        if widths[i] > 28 * 8 + 36 or room < 0:
            break
        short.add(i)

    def mark(row):
        count = iter(range(len(widths)))

        def cell(m):
            tiny = len(widths) <= 4 and len(text_of(m[3])) <= 18        # also in a column with long cells
            return f'<{m[1]} class="k"{m[2]}>{m[3]}</{m[1]}>' if next(count) in short or tiny else m[0]
        return re.sub(r"<(t[hd])([^>]*)>(.*?)</\1>", cell, row[0], flags=re.S)
    return '<table class="t">\n' + re.sub(r"<tr>.*?</tr>", mark, text, flags=re.S) + "</table>\n"


markdown.renderer.register("table", table)


class Book:
    """The outline in PROGRESS.md, joined with the chapter files that exist."""

    def __init__(self, folder):
        self.written = {p.stem: p for p in sorted(folder.glob("*.md"))}
        self.parts, self.titles = [], {}
        for line in (lib.ROOT / "PROGRESS.md").read_text(encoding="utf-8").split("\n"):
            if m := re.match(r"### (Part \d+: .+|Final project|Appendices)", line):
                self.parts.append((m[1], []))
            elif m := re.match(r"- (\d\d-\d\d[a-z]?-[\w-]+) \| (.+?) \|", line):
                self.add(m[1], m[2])
            elif m := re.match(r"- (\d\d-99) (Part \d+ wrap-up)", line):
                slug = next((s for s in self.written if s.startswith(m[1])), m[1] + "-wrap-up")
                self.add(slug, m[2])
        extra = [s for s in self.written if s not in self.titles]
        if extra and folder == lib.CONTENT:
            raise BookError(0, f"{extra[0]}.md is not in the outline in PROGRESS.md")
        if extra:
            self.parts.insert(0, ("Sample", []))
            for slug in extra:
                self.parts[0][1].append((slug, lib.Chapter(self.written[slug]).title))
                self.titles[slug] = self.parts[0][1][-1][1]

    def add(self, slug, title):
        self.parts[-1][1].append((slug, title))
        self.titles[slug] = title


# One hue for each part, so far apart that neighbours never look alike.
HUES = (265, 200, 310, 65, 235, 345, 170, 285, 90, 215,
        325, 145, 250, 50, 185, 300, 125, 225, 335, 75)


def hue_of(number):
    return HUES[(int(number) - 1) % len(HUES)]


def number_of(slug):
    """The number shown in the contents: 2 for 06-02, a star for a wrap-up."""
    number = slug.split("-")[1].lstrip("0")
    return "★" if number == "99" else number


def style_with_fonts():
    """style.css with the fonts inside. The browser waits for the style sheet, so
    the first text on the screen already has the right font."""
    def inline(match):
        data = base64.b64encode((lib.KIT / match[1]).read_bytes()).decode("ascii")
        return f'url("data:font/woff2;base64,{data}")'

    css = (lib.KIT / "style.css").read_text(encoding="utf-8")
    return re.sub(r'url\("(fonts/[^"]+\.woff2)"\)', inline, css)


# The ways to read from index.html: whole parts ("06") and single chapters ("11-05").
# "Everything" needs no list. Keep the words in ui-kit/index.html in step with this.
FIRST = ["01", "02", "03", "04", "05", "06", "07", "08", "09", "11-01", "11-02", "11-05", "11-07",
         "11-11", "12"]
ROUTES = {
    "first": FIRST,
    "firmware": [*FIRST, "11-03", "11-04", "11-10", *(f"13-0{n}" for n in range(1, 8)), "13-23", "14-01",
                 "14-05", "14-06", "16", "17", "18", "19", "20", "21"],
}


def route(names, slugs):
    """The chapters of a route, in the order of the book."""
    for name in names:
        if not any(s.startswith(name + "-") for s in slugs):
            raise BookError(0, f"a route names {name}, which does not exist")
    return [s for s in slugs if any(s.startswith(name + "-") for name in names)]


def text_of(html):
    return unescape(re.sub(r"<[^>]+>", "", html)).strip()


SITE = "https://shabharishsj.github.io/c-book/"      # only for the previews of links


def about(body):
    """One or two sentences about a chapter: its goals, or else its first paragraph."""
    goals = re.search(r'<[^>]*box-goals.*?<ul>(.*?)</ul>', body, re.S)
    first = re.search(r"<p>(.*?)</p>", body, re.S)
    text = ". ".join(text_of(g).rstrip(".") for g in re.findall(r"<li>(.*?)</li>", goals[1], re.S)) + "." if goals \
        else text_of(first[1]) if first else ""
    text = " ".join(text.split())
    return text if len(text) <= 200 else text[:200].rsplit(" ", 1)[0].rstrip(",.:;") + " ..."


def head(title, text, page):
    """The icon, and what a chat or a search engine shows for a link to this page."""
    def meta(name, value, key="property"):
        return f'<meta {key}="{name}" content="{escape(value)}">'
    return "\n".join([
        '<link rel="icon" href="icon.svg" type="image/svg+xml">',
        '<link rel="apple-touch-icon" href="touch-icon.png">',
        meta("description", text, "name"), meta("og:title", title), meta("og:description", text),
        meta("og:type", "website"), meta("og:site_name", "The C Book"), meta("og:url", SITE + page),
        meta("og:image", SITE + "preview.png"), meta("og:image:width", "1200"), meta("og:image:height", "630"),
        meta("og:image:alt", "The C Book, with a small C program"),
        meta("twitter:card", "summary_large_image", "name")])


# Sections that every chapter has. Their words are only repetitions.
NOT_SEARCHED = ("Exercises", "Quiz", "Summary")


def sections(body):
    """For the search: [id, heading, 1 if it is folded away, its words in code and in bold]."""
    found = []
    parts = re.split(r'(<details class="tier[^>]*><summary>)?<h([23]) id="([^"]+)">(.*?)</h\2>', body)
    folded = skip = False
    for tier, level, anchor, heading, inside in zip(*(parts[i::5] for i in range(1, 6))):
        heading = text_of(heading)
        if level == "2":
            folded, skip = bool(tier), heading in NOT_SEARCHED
        if skip:
            continue
        inside = re.sub(r"<pre.*?</pre>", " ", inside, flags=re.S)
        words = [text_of(w).lower() for w in re.findall(r"<(?:code|strong)[^>]*>(.*?)</(?:code|strong)>", inside)]
        count = Counter(w.rstrip("().,:") if w[:1].isalnum() else w for w in words if 2 < len(w) <= 40)
        found.append([anchor, heading, int(folded), "|".join(f"{w}*{n}" for w, n in count.most_common(40))])
    return found


def glossary(book):
    """[word, meaning, chapter] for each row of the glossary."""
    path = next((p for s, p in book.written.items() if s.endswith("-glossary")), None)
    rows = re.findall(r"(?m)^\| \*\*(.+?)\*\* \| (.+?) \| \[[^\]]*\]\(([\w-]+)\.md\) \|$",
                      path.read_text(encoding="utf-8")) if path else []
    return [[word, re.sub(r"[`*]", "", meaning), slug] for word, meaning, slug in rows]


def build_site(source, target):
    book = Book(source)
    template = (lib.KIT / "page.html").read_text(encoding="utf-8")
    index = (lib.KIT / "index.html").read_text(encoding="utf-8")

    def fill(text, **values):
        return re.sub(r"\{\{(\w+)\}\}", lambda m: values[m[1]], text)

    searched = []
    pages, order = {}, [s for _, chapters in book.parts for s, _ in chapters if s in book.written]
    for i, slug in enumerate(order):
        chapter = lib.Chapter(book.written[slug])
        try:
            lib.validate(chapter)
            body = Page(chapter, book).nodes(chapter.nodes)
        except BookError as err:
            raise BookError(0, f"{slug}: {err}") from None
        around = ""
        for step, name in ((-1, "Previous"), (1, "Next")):
            if 0 <= i + step < len(order):
                other = order[i + step]
                around += (f'<a class="{name.lower()}" href="{other}.html"><small>{name}</small>'
                           f'{escape(book.titles[other])}</a>')
        part = next(p for p, chapters in book.parts if slug in dict(chapters))
        searched.append([slug, book.titles[slug],              # the glossary is searched word by word
                         [] if slug.endswith("-glossary") else sections(body)])
        pages[slug + ".html"] = fill(template, head=head(chapter.title, about(body), slug + ".html"), part=escape(part), title=escape(chapter.title), id=chapter.id,
                                     hue=str(hue_of(slug[:2])), number=str(int(slug[:2])),
                                     slug=slug, body=body, around=around)

    contents, done = "", 0
    for part, chapters in book.parts:
        rows = ""
        for slug, title in chapters:
            if slug in book.written:
                done += 1
                rows += (f'<li data-slug="{slug}"><span class="num">{number_of(slug)}</span>'
                         f'<a href="{slug}.html">{escape(title)}</a></li>')
            else:
                rows += (f'<li class="soon"><span class="num">{number_of(slug)}</span>'
                         f'<span>{escape(title)} <span class="vh">(not written yet)</span></span></li>')
        m = re.match(r"(?:Part (\d+): )?(.+)", part)
        total = f"{len(chapters)} chapter{'s' if len(chapters) > 1 else ''}"
        is_open = " open" if any(s in book.written for s, _ in chapters) else ""
        contents += (f'<details class="part"{is_open}><summary><span class="num hue" style="--ph: {hue_of(m[1] or 1)}">{m[1] or ""}'
                     f'</span>{escape(m[2])}<small>{total}</small></summary><ol>{rows}</ol>'
                     f'</details>')
    start = f'<a class="btn" href="{order[0]}.html" id="start">Start reading</a>' if order else ""
    pages["index.html"] = fill(index, contents=contents, start=start,
                               head=head("The C Book", "Learn C from your very first program to the software inside a "
                                         "device. Free, with real program outputs, diagrams, quizzes and exercises.", ""),
                               count=f"{done} chapters." if done == len(book.titles) else
                               f"{done} of {len(book.titles)} chapters are written so far. Grey ones are still to come.")
    data = {"parts": [{"title": part, "hue": hue_of((re.findall(r"\d+", part) or [1])[0]), "chapters": [[s, t, s in book.written, number_of(s)]
                                                       for s, t in chapters]}
                      for part, chapters in book.parts]}
    if source == lib.CONTENT:
        data["routes"] = {name: route(names, order) for name, names in ROUTES.items()}

    # Everything was built without an error, so replace the old site now.
    target.mkdir(parents=True, exist_ok=True)
    for old in target.glob("*.html"):
        if old.name not in pages:
            old.unlink()
    for name, text in pages.items():
        (target / name).write_text(text, encoding="utf-8", newline="\n")
    (target / "book.js").write_text("window.BOOK = " + json.dumps(data, ensure_ascii=False)
                                    + ";\n", encoding="utf-8", newline="\n")
    found = {"words": glossary(book), "pages": searched}
    (target / "search.js").write_text("window.SEARCH = " + json.dumps(found, ensure_ascii=False, separators=(",", ":"))
                                      + ";\n", encoding="utf-8", newline="\n")
    shutil.copyfile(lib.KIT / "script.js", target / "script.js")
    (target / "style.css").write_text(style_with_fonts(), encoding="utf-8")
    for name in ("icon.svg", "touch-icon.png", "preview.png"):
        shutil.copyfile(lib.KIT / name, target / name)
    shutil.copytree(lib.KIT / "fonts", target / "fonts", dirs_exist_ok=True)
    print(f"OK built {len(order)} chapter pages and index.html in "
          f"{target.relative_to(lib.ROOT)}/")


def reader_view(target):
    """The chapter without solutions, quiz answers and outputs the reader must predict."""
    paths = lib.find_chapters(target)
    if len(paths) != 1:
        raise BookError(0, f"no chapter found for '{target}'")
    chapter = lib.Chapter(paths[0])
    lib.validate(chapter)
    lines = [None, *chapter.lines]                      # so that lines[1] is line 1

    def blank(first, last, text=""):
        lines[first:last + 1] = [text] + [None] * (last - first)
    for n in chapter.walk():
        if lines[n.line] is None:                       # inside something already hidden
            continue
        inner, in_why = range(n.line + 1, n.end), False
        if n.kind == "box" and n.name == "solution":
            blank(n.line, n.end, "(The solution is hidden.)")
        elif n.kind == "fence" and n.name == "output" and "predict" in n.opts:
            opts = lib.run_opts(chapter.program(n), n)
            given = "".join(f" {k}: {opts[k]!r}." for k in ("input", "args") if opts.get(k))
            blank(n.line, n.end, f"(Predict the output of this program.){given}")
        elif n.kind == "fence" and n.name == "find-bug":
            blank(n.line, n.end, f"(Find the bug in {n.opts['for']}: which line, and why?)")
        elif n.kind == "fence" and n.name == "reorder":
            program = chapter.program(n)
            first, last = lib.line_range(n, program)
            part = program.body[first - 1:last]
            mixed = [part[i] for i in shuffled(len(part), chapter.id + program.file)]
            blank(n.line, n.end, "\n".join([n.text, "(Put these lines in order:)", *mixed]))
        elif n.kind == "fence" and n.name == "quiz":
            for i in inner:
                if lines[i].startswith("why:"):
                    in_why = True
                elif lines[i].startswith("Q:"):
                    in_why = False
                if lines[i].startswith("why:") or (in_why and lines[i].strip()):
                    lines[i] = None
                else:
                    lines[i] = re.sub(r"^- \[x\]", "- [ ]", lines[i]).split(" :: ")[0]
    lib.TMP.mkdir(exist_ok=True)
    out = lib.TMP / "reader-view.md"
    out.write_text("\n".join(s for s in lines if s is not None), encoding="utf-8", newline="\n")
    print(f"OK saved {out.relative_to(lib.ROOT)}")


def main():
    args = sys.argv[1:]
    try:
        if not args:
            build_site(lib.CONTENT, lib.HTML)
        elif args == ["--sample"]:
            build_site(lib.SAMPLE, lib.TMP / "html")
        elif len(args) == 2 and args[0] == "--reader-view":
            reader_view(args[1])
        else:
            sys.exit(__doc__)
    except BookError as err:
        sys.exit(f"FAIL {str(err).removeprefix('line 0: ')}")


if __name__ == "__main__":
    main()
