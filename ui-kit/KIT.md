# UI kit: design plan

Status: plan, waiting for approval. Step 3a builds it and replaces this page with the
exact formats that the scripts accept.

## Look
- Calm, friendly, roomy. Warm off-white page and dark slate text; deep blue-grey in dark
  mode. One teal accent for links, buttons and progress.
- System fonts only. Body 18px (17px on phones), line height 1.65, about 70 characters.
- Each box type has its own icon, label and colour. Colour is never the only signal.
- Contrast at least 4.5:1, visible keyboard focus, reduced motion respected.

## Page
Sidebar (parts and chapters, a drawer on phones) | top bar (progress, Core only, theme)
| chapter | previous and next. The chapter follows the template in SPEC.md.
index.html: cover, three routes, contents with ticks, badges, reset progress.

## Blocks in .md files
Everything stays readable as plain Markdown.

| Block | Written as | Shown as |
|---|---|---|
| Program | fence: ```` ```c file=swap.c ```` plus options | code, line numbers, copy button |
| Output | fence: ```` ```output for=swap.c ```` | terminal panel, filled by --fill |
| Shell session | fence: ```` ```console ```` | terminal panel, tested |
| Named file | fence: ```` ```make file=Makefile ````, also cmake, ld, s | code |
| Boxes | `::: tip` ... `:::` | labelled box |
| Difficulty | heading ends in `[Core]`, `[Deeper]` or `[Expert]` | last two collapsed |
| Data activity | fence: ```` ```quiz ````, `step-through`, `memory-diagram` and so on | activity |

Box types: mental-model, tip, fun-fact, mistake, under-the-hood, in-firmware, bug-story,
wondering, warm-up, goals, summary, hint, solution.
Program options: compiler, flags, args, env, input, exit, build-only, should-fail,
varying-output, not-tested (with a reason), sanitize=off (with a reason), broken.

## Activities
Step-through (lines plus live variables) | memory visualiser (name, address, value,
arrows) | predict the output | find the bug | quiz with explanations | reorder the lines |
bit playground (binary, hex, masks) | stepped hints and hidden solution.
Outputs were recorded earlier from real runs, and the page says so. It never claims to
run C.

## Diagrams
Drawn from data: memory boxes, flow, layers/stack, timeline (signals, interrupts, tasks).
Each has a text description for screen readers.

## Points and badges
Exercise 10, challenge 20, project 50, awarded when the reader ticks "my program passed"
after using the try script. One badge per part. Nothing for clicking or scrolling.
Saved in localStorage; if that fails, the site still works and says progress is not kept.

## Rules
One style.css and one script.js, no per-page CSS. Plain JavaScript, no modules, no
fetch(), no CDN. Works by double-clicking html/index.html. Add a component only if none
fits, and record it here.

## Tools
Python 3 standard library, plus one Markdown library in tools/.venv for the build only.
