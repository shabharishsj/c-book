"""Draw the flow, layers, timeline and memory-map blocks. build.py uses this file.

A flow block is a set of boxes and arrows. The longest way through it becomes a column from top
to bottom. All other answers of a question go to the right.
"""
from html import escape

from booklib import BookError

UP, DOWN = "↑ back to:", "↓ go on at:"


def cell(kind, column, first, last, inside=""):
    place = f"grid-area:{first}/{column}/{last + 1}/{column + 1}"
    return f'<div class="{kind}" style="{place}">{inside}</div>'


class Flow:
    def __init__(self, line, rows, kinds, inline, indent=False):
        self.line, self.kinds, self.inline, self.indent = line, kinds, inline, indent
        self.nodes, self.exits = [], {}
        for row in rows:
            for i, (label, text) in enumerate(row):
                if text not in self.exits:
                    self.nodes.append(text)
                    self.exits[text] = []
                if i and (label, text) not in self.exits[row[i - 1][1]]:
                    self.exits[row[i - 1][1]].append((label, text))
        targets = {t for out in self.exits.values() for _, t in out}
        self.roots = [n for n in self.nodes if n not in targets] or self.nodes[:1]

    def html(self):
        asks = any(n.endswith("?") for n in self.nodes)
        forks = any(len(out) > 1 for out in self.exits.values())
        if self.indent or forks and not asks and len(self.roots) == 1:
            self.drawn = set()
            return f'<div class="tree">{self.tree(self.roots[0])}</div>'
        return self.chart()

    # ---- boxes

    def kind(self, text):
        if text in self.kinds:
            return self.kinds[text]
        if text.endswith("?"):
            return "ask"
        return "still" if text in self.roots or not self.exits[text] else ""

    def box(self, text):
        return f'<span class="node {self.kind(text)}"><span>{self.inline(text)}</span></span>'

    def jump(self, text, words):
        """A small note instead of a line that would cross half of the diagram."""
        return f'<span class="node jump"><span><i>{words}</i> {self.inline(text)}</span></span>'

    # ---- a tree: every branch is indented under its box

    def tree(self, text):
        out, self.drawn = self.box(text), self.drawn | {text}
        while len(self.exits[text]) == 1 and not self.indent:
            text = self.exits[text][0][1]
            out += '<div class="down"></div>'
            if text in self.drawn and self.exits[text]:
                return out + self.jump(text, "↑ see above:")
            self.drawn.add(text)
            out += self.box(text)
        if self.exits[text]:
            branches = "".join(f"<li>{self.tree(t)}</li>" for _, t in self.exits[text])
            out += f"<ul>{branches}</ul>"
        return out

    # ---- a chart: one column, and answers to the right

    def reach(self, text, seen):
        """How good a way is for the main column: more questions first, then more boxes."""
        if text in seen:
            return (0, 0)
        ways = [self.reach(t, seen | {text}) for _, t in self.exits[text]] or [(0, 0)]
        best = max(ways)
        return (best[0] + (len(ways) > 1), best[1] + 1)

    def main_column(self):
        text = max(self.roots, key=lambda r: self.reach(r, set()))
        column, labels = [text], [""]
        while self.exits[text]:
            seen = set(column)
            label, text = max(enumerate(self.exits[text]), key=lambda e: (
                self.reach(e[1][1], seen), self.kinds.get(e[1][1]) != "bad", e[0]))[1]
            labels.append(label)
            column.append(text)
            if text in seen:                       # a loop: the column ends with a jump
                break
        return column, labels

    def side(self, text, column, here):
        """The boxes of one answer that goes to the right, and the box where it joins the column.

        A real line can join it only if nothing else goes to the right on the way there.
        """
        out, seen = [], set()
        while True:
            if out and text in column[here + 1:] and all(
                    len(self.exits[t]) == 1 for t in column[here + 1:column.index(text)]):
                return out, text
            if (text in column and self.exits[text]) or text in seen:
                return out + [self.jump(
                    text, UP if text in seen or column.index(text) <= here else DOWN)], None
            out.append(self.box(text))
            self.drawn.add(text)
            seen.add(text)
            if len(self.exits[text]) > 1:
                raise BookError(self.line, f"'{text}' stands beside the main column, so it cannot "
                                "have two answers. Ask the questions one after the other")
            if not self.exits[text]:
                return out, None
            text = self.exits[text][0][1]

    def entries(self, column):
        """Boxes that come in from the right: {box in the column: [ways that lead to it]}."""
        found = {}
        for text in self.roots:
            way = []
            while text not in column:
                if len(self.exits[text]) != 1:
                    raise BookError(self.line, f"'{text}' is not connected with '{column[0]}'")
                way.append(self.box(text))
                self.drawn.add(text)
                text = self.exits[text][0][1]
            if way:
                found.setdefault(text, []).append(way)
        return found

    def chart(self):
        column, labels = self.main_column()
        self.drawn = set(column)
        entries, out = self.entries(column), []
        joins = {}                                 # box: last row of an answer that comes back to it
        row = free = top = 1                             # free: first empty row on the right

        def right(way, first):
            for i, box in enumerate(way):
                if i:
                    out.append(cell("down", 3, first + 2 * i - 1, first + 2 * i - 1))
                out.append(cell("at", 3, first + 2 * i, first + 2 * i, box))

        def arrow(kind, label, at, from_line):
            text = f"<b>{escape(label)}</b>" if label else ""
            out.append(cell(kind, 2, at, at, text))
            if from_line:                          # it leaves or meets the line, not a box
                out.append(cell("half", 1, at, at))

        for i, text in enumerate(column):
            again = text in column[:i]
            others = [] if again else [
                (label, t) for label, t in self.exits[text]
                if i + 1 == len(column) or (label, t) != (labels[i + 1], column[i + 1])]
            before = top
            ways = [] if again else entries.get(text, [])
            if i:
                row += 2
                for n, way in enumerate(ways):
                    start = max(free, row - 2 * len(way) + 2)
                    row = start + 2 * len(way) - 2
                    right(way, start)
                    arrow("left" if n + 1 == len(ways) else "left join", "", row, n + 1 < len(ways))
                    free = row + 2
                    row += 2 * (n + 1 < len(ways))
            if others:
                row = max(row, free)
            if not again and text in joins and i:
                last, meet = joins[text], max(row - 1, joins[text] + 1)
                row = meet + 1
                if meet > last + 1:
                    out.append(cell("pipe", 3, last + 1, meet - 1))
                out.append(cell("corner", 3, meet, meet))
                arrow("left join", "", meet, True)
                free = max(free, row + 2)
            if i:
                label = f"<b>{escape(labels[i])}</b>" if labels[i] else ""
                out.append(cell("down", 1, before + 1, row - 1, "" if late else label))
                if late:                           # below the other answers, next to the tip
                    out.append(cell("word", 1, row - 1, row - 1, label))
            out.append(cell("at", 1, row, row, self.jump(text, UP) if again else self.box(text)))
            late, top = len(others) > 1, row
            for n, (label, target) in enumerate(others):
                row = max(top + 2 * n, free)
                way, meets = self.side(target, column, i)
                if meets and (len(others) > 1 or entries.get(meets)):
                    way, meets = way + [self.jump(meets, DOWN)], None
                right(way, row)
                arrow("right", label, row, n > 0)
                free = row + 2 * len(way)
                if meets:
                    joins[meets] = free - 2
        lost = [n for n in self.nodes if n not in self.drawn]
        if lost:
            raise BookError(self.line, f"'{lost[0]}' is not connected with '{column[0]}'")
        wide = " wide" if free > 1 else ""
        return f'<div class="chart{wide}">{"".join(out)}</div>'


def layers(data, inline):
    rows = "".join(f'<div class="layer"><b>{inline(r[0])}</b>'
                   + "".join(f"<span>{inline(c)}</span>" for c in r[1:]) + "</div>" for r in data)
    columns = max(1, max(map(len, data), default=1) - 1)    # all but the last, which is wide
    # Many short cells, such as bits or an array, stay below each other also on a phone.
    short = columns > 3 and all(len(c.strip("`")) < 10 for r in data for c in r[1:])
    return f'<div class="grid{" cells" if short else ""}" style="--cols:{columns}">{rows}</div>'


def timeline(unit, end, lanes):
    rows = ""
    for name, spans in lanes:
        bars = "".join(f'<span class="bar" style="left:{a / end:.2%};width:{(b - a) / end:.2%}"'
                       f'>{escape(label)}</span>' for a, b, label in spans)
        rows += f'<div class="lane"><b>{escape(name)}</b><div class="track">{bars}</div></div>'
    marks = sorted({x for _, spans in lanes for a, b, _ in spans for x in (a, b)})
    ticks = "".join(f'<span style="left:{m / end:.2%}">{m:g}</span>' for m in marks)
    return rows + (f'<div class="lane ticks"><b>Time {f"({escape(unit)})" if unit else ""}</b>'
                   f'<div class="track">{ticks}</div></div>')


def memory_map(rows, opts, inline):
    """Areas of memory, one above the other, with arrows from code to its place."""
    out = [f'<div class="edge">{escape(opts.get("top", "high addresses"))}</div>']
    for kind, title, note, values, code in rows:
        kind, _, grow = kind.partition(" ")
        grow = grow and {"stack": "grows down", "heap": "grows up"}[kind]
        arrow = f'<i class="grow"><i>{grow}</i></i>' if grow else ""
        boxes = "".join(f'<span class="v">{escape(v.strip())}</span>'
                        for v in values.split(";") if v.strip())
        text = (f"<b>{inline(title)}</b><small>{inline(note)}</small>"
                + (f'<div class="vals">{boxes}</div>' if boxes else ""))
        out.append(f'<div class="area {kind}{" grows" if grow else ""}">{arrow if kind == "heap" else ""}{text}'
                   f'{arrow if kind == "stack" else ""}</div>')
        if code:
            lines = "<br>".join(escape(c.strip()) for c in code.split(" / "))
            out.append(f'<i class="line"></i><div class="from">{lines}</div>')
    out.append(f'<div class="edge">{escape(opts.get("bottom", "low addresses"))}</div>')
    legend = ('<div class="key"><span class="stack">comes and goes with each function</span>'
              '<span class="heap">you ask for it, and give it back</span>'
              '<span class="static">there during the whole program</span></div>') if "key" in opts else ""
    return f'<div class="areas">{"".join(out)}</div>{legend}'
