# UI kit: block formats and tools

Every format the scripts accept. `tools/sample/00-01-kit-sample.md` shows each one in use.
After a change to tools/ or ui-kit/: `wsl -- python3 tools/selftest.py`, then check all.

## Rules for a chapter file
- Name: `06-02-the-swap-example.md`. It must be in the outline in PROGRESS.md.
- First line `# Title`. Then `##` sections ending in `[Core]`, `[Deeper]` or `[Expert]`.
  Deeper and Expert fold away everything up to the next heading of the same level.
- Special blocks start at the left edge, never indented inside a list.
- Options are words or `key=value`. Quote values with spaces: `args="4 5"`. In a value,
  `\n` is a new line. Unknown options are errors.
- Link to a chapter with `[text](06-02-the-swap-example.md)`. No link appears until it exists.
- Raw HTML is shown as text, never used.
- In a table, write a `|` as `\|`, also inside code. The page shows it without the backslash.

## Boxes: `::: name Optional title` ... `:::`
mental-model, tip, fun-fact, mistake, under-the-hood, in-firmware, bug-story, wondering,
goals, summary. Boxes may hold any block, including other boxes.
- `::: exercise 2 Title` (10 points), `::: challenge 5 Title` (20), `::: project 1 Title` (50).
  Numbers are unique in a chapter. Inside, use `::: hint` (one or more) and `::: solution`.
- The first program inside the solution is what try.py uses, so it needs an output block.
  Several output blocks with different `input=` are several tests.
- A part's badge comes from the `project` box in that part's chapters.

## Programs: ```` ```c file=swap.c OPTIONS ```` (or cpp)
| Option | Meaning |
|---|---|
| `args= input= env= exit=` | how to run it; exit is a number, a signal (SIGSEGV) or any |
| `std=gnu17`, `flags="-lm"`, `drop="-Wpedantic"` | change the build command |
| `compiler=` | gcc, g++ or arm-none-eabi-gcc (Cortex-M3, compiled but not run) |
| `with="util.c"` | other source files to build with it |
| `part` | a source file that is not a program of its own (.h files never are) |
| `needs="gcc>=15"` | SKIPPED if the tool is missing or older |
| `build-only`, `should-fail` | do not run it; it must not compile |
| `broken` | wrong on purpose; must have an output block that shows the problem |
| `starter` | starter file of an exercise; must not pass yet |
| `varying-output`, `quiet` | output changes on each run; prints something not shown |
| `threads` | also run with ThreadSanitizer |
| `sanitize-off="why"`, `not-tested="why"` | skip sanitizers and Valgrind; skip everything |
| `hidden`, `timeout=10` | not shown on the page (for find-bug); seconds, normally 5 |

A `c` fence without `file=` is a snippet: shown, not tested. Any other named file, such as
```` ```make file=Makefile ````, is saved with the programs. All files share one folder.

Good programs must give no warnings at -O0 and -O2, the same output at both, and no report
from ASan, UBSan or Valgrind.

## Output: ```` ```output for=swap.c ````  (leave blank, then use --fill)
Shows what a person sees in a terminal, including typed input.
- `args= input= env= exit=` replace the program's own, for a second test.
- `predict`: the reader types a guess first. Hidden in the reader view. The page shows the input= or args=.
- `stream=stdout` or `stderr`: one stream only, recorded through a pipe.
- `tool=compiler|sanitizer|tsan|valgrind|O2`: a report, for broken or should-fail programs.
- `match="key words"` (a regular expression): only this must match. Needed for sanitizer,
  tsan and valgrind, whose reports change on each run. `lines=1-6` keeps only those lines.

## Shell sessions: ```` ```console ````
Lines `$ command` (`> ` continues one), each followed by its output. Runs in bash on a fresh
copy of the chapter's files, shown as `~/chapter-name`.
Options: `continue` (same shell and files as the console block before), `setup="hidden command"`,
`needs=`, `match=`, `varying-output`, `not-tested="why"`, `timeout=` (normally 20).
`$FREERTOS` is the folder of the FreeRTOS kernel, and `needs="FreeRTOS"` skips the block if it is missing.

## Activities
```` ```quiz ````: `Q: question`, options `- [x] text :: feedback` and `- [ ] text`, then
`why: explanation`. Exactly one [x]. Repeat for more questions. The page keeps this order, so put
the right answer in a different place each time.

```` ```step-through for=swap.c vars="main::a, *x, temp" ````: rows `LINE | note`; --fill adds
the values just before that line runs. Lines are stops in running order, so repeat a line for
each turn of a loop, also the line with its condition. `main::a` is `a` in the caller. Write `temp = ?` where a variable has no
value yet; it stays. `-` means it does not exist there. Takes args= input= env=.

```` ```memory-diagram title="..." ````: stages `# Caption`, groups `[main]`, rows
`name | address | value`, pointers `p | 1008 | 1000 -> a` (or `-> main.a`).
Without `for=` the page says the addresses are made up. With `for=swap.c`, write
`# Caption | LINE` and leave address and value blank for --fill; arrows are then verified.
A group is a function name, or heap, stack or static.

```` ```find-bug for=broken.c line=7 ````: rows `line 7: explanation`; other lines are optional.
```` ```reorder for=ex1.c lines=5-8 ````: the body is the task. Mixes those program lines. Only
use lines with one right order.
```` ```bits ````: `prompt:`, `width:` 8, 16 or 32, `value:`, optional `mask:`, `goal:`,
`names:` (one per bit, highest first, `-` for none).

## Diagrams (each needs `alt="text description"`)
- `flow`: `Source -> Compiler -> Program`, `x > 3? -yes-> Print`. A box ending in ? is a question.
  - The same text is the same box, so a question with two answers takes two rows. The longest way
    is drawn from top to bottom, the other answers go to the right.
  - End a box in `[good]` or `[bad]` if it is a right or a wrong end: `-no-> refuse it [bad]`.
  - A box beside the column cannot have two answers. Ask the questions one after the other.
  - An arrow back to an earlier box becomes a note, "back to: ...". Short labels: 1 to 3 words.
  - Several rows into one box: they come in from the right. Branches without any question are
    drawn as an indented tree. The option `tree` indents every step, for folders inside folders.
- `memory-map`: areas of memory, high addresses first: `stack grows | Stack | note | x = 5; p |
  int x = 5; / int *p;`. That is kind, title, note, values in it (`;` between them), code that
  points to it (` / ` for a new line). Kinds: stack, heap (both also with `grows`), static, free.
  Options: `key` explains the colours; `top=` and `bottom=` replace "high/low addresses".
- `layers`: `Name | detail | detail`, top to bottom. Write a `|` that is meant as text as `\|`. Rows of
  4 or more short cells (bits, an array) stay aligned on a phone, too. For memory, use `memory-map`.
- `timeline`: `unit: ms`, then `main | 0-4 work, 6-9 work`.

## Tools (run from the book folder)
- `wsl -- python3 tools/check.py 06-02 [--fill]`, or `all`, or a path.
- `wsl -- python3 tools/build.py`, `--reader-view 06-02` or `--sample`.
- `wsl -- python3 tools/try.py 06-02 3` reads my-work/06-02/ex3.c, or all of .../ex3/.
- `wsl -- python3 tools/selftest.py` proves the scripts, including 16 planted faults.
- booklib.py is shared code; diagrams.py draws the diagrams. build.py needs mistune: `python3 -m venv tools/.venv &&
  tools/.venv/bin/pip install mistune`.
- Chapters outside content/ are extracted to tools/tmp/code/, never to code/.
- `check` also fails a normal chapter that lacks a required part of the template.

## Design
- Modern and minimal: one flat background, thin lines, no shadows, no frames around frames.
  Space and type do the work. Before adding a border, a tint or a colour, try without it.
- Layout: contents on the left, chapter in the middle, progress, sections and exercises as plain
  text on the right. Light and dark mode; colours are variables at the top of style.css.
- Each part has its own colour (HUES in build.py, written into the page as --h): title area with the part
  number, links, buttons, the line above a section, the current place. Green is right, red is wrong or
  broken. Code uses three quiet colours. Approved by the reader on 2026-12-31.
- Diagrams do not use the colour of the part: blue is always the stack or a question, orange the heap.
- Three themes: White, Warm, Dark (data-theme, and data-warm for Warm). A new grey needs all three.
  Colours are oklch() with fixed lightness, so every hue keeps a contrast of at least 4.5.
- Everything visual (diagrams, memory, step-through, bits) has the "version A" style, approved
  2026-12-30: soft fills, thin outlines, dark arrows. Blue is a question or the stack, orange the
  heap, red a wrong end, green a right end, grey everything else. Samples: ui-kit/samples/.
- Each kind of box has its own colour, always with the same meaning (--bh in style.css), and also a line
  icon and a label (LABELS in build.py). Green: tip. Amber: stories. Violet: mental model. Pink: wondering.
  Teal: firmware, under the hood. Blue: goals, summary. Red: mistake. Exercises: the colour of the part.
  Exercises and mistakes stand on the page under a thin line, because they hold code.
- Tables of the text (class t, style "A", approved 2027-01-01): a thin frame, a header in the colour of the part. build.py marks
  columns with only short cells (class k): they never break. In wide windows a table may be wider than the text, up to 62rem.
  On phones, cells are tighter and everything may break. Samples: ui-kit/samples/tables.html.
- A tab in code or output is eight places wide, as in a terminal.
- Code has a grey surface; output has only an outline, so the two are easy to tell apart.
- Fonts: Inter for text, JetBrains Mono for code, both in ui-kit/fonts/ with their licences (SIL
  Open Font License) and copied to html/fonts/. Ligatures are off, so != and -> look as typed.
  build.py puts the fonts into html/style.css as data, so the first text already has the right font and
  nothing jumps. "Inter wait" and "Mono wait" are system fonts of the same width, for emergencies.
  Text is 16px (17px in windows of 2200px or more). Every box has an icon and a label, so colour is never the
  only signal.
- Windows of 1600px or more: code, output, step-through,
  memory, find-bug and timelines fill the middle. Running text, and boxes that hold only text
  or questions, stop at --measure (44rem, or 48rem from
  2200px: about 85 characters a line). A program beside its output has that same width, so the
  edges line up. Code of up to 24 characters in a sentence never splits over two lines. The right column shows progress,
  the `##` sections ("On this page") and this chapter's exercises, built by script.js.
- Where there is room, a program stands beside its output, and a step-through beside its values.
  This needs the output blocks directly below the program, with no text in between.
- One style.css, one script.js, no per-page CSS, no modules, fetch() or CDN. book.js is
  generated data for the contents list. Works by double-clicking html/index.html.
- Icon and link previews: icon.svg (tab), touch-icon.png (phones) and preview.png (1200 x 630, for chats) are in ui-kit/.
  build.py writes the description of each page from its goals, or from its first paragraph. SITE is the public address.
- Search (button "Search", `/` or Ctrl+K): build.py writes html/search.js with all headings, the words in code and in bold
  below them, and the glossary. It is about 500 KB, so script.js loads it only when somebody searches.
- "Continue" on the cover: script.js saves the last place under the key c-book-last (an element and a distance). A short look
  (less than half a window) and the appendices do not count. A finished chapter leads to the next one.
- Routes: the lists are in build.py (ROUTES), the texts in ui-kit/index.html. Keep both in step. The choice changes the "Next"
  links, the count of chapters and the contents (other chapters are pale). "First read" switches "Core only" on.
- Outputs were recorded earlier; the page never claims to run C.
- Progress is kept in localStorage. Checked in Edge. Other browsers may treat files opened
  from disk differently (not checked); if saving fails, the page says "not saved".
- Add a component only if none fits, and record it here.
