# For everyone who changes the book, and for AI agents

The working rules are in `CLAUDE.md`. They hold for every agent, not only for Claude.

1. Read `CLAUDE.md`, and then the files that it names: `PROGRESS.md` (start with "Next step"),
   `ui-kit/KIT.md`, `ui-kit/VOICE.md` and `SPEC.md`.
2. Set up the tools (see below). On Linux, leave out the `wsl --` in front of the commands.
3. Change only `content/*.md`. `html/` and `code/` are made from it by the scripts.
4. Never type the output of a program by hand. Leave the block empty, and run `check.py ID --fill`.
5. Before you commit a chapter: check it, build the site, and update `PROGRESS.md` and `COVERAGE.md`.
6. The review by a beginner is described in `.claude/agents/newbie.md`. Without sub-agents, do it
   yourself in a separate pass, with only the text from `build.py --reader-view ID`.

## Setup

Only needed for changing the book, not for reading it. You need Linux (or Ubuntu in WSL on Windows)
with `gcc`, `gdb`, `valgrind` and Python 3. The versions in use are listed in `PROGRESS.md`. Other
versions of GCC print some messages differently, and the check then reports a difference. Run once:

```
python3 -m venv tools/.venv && tools/.venv/bin/pip install mistune==3.4.0
```

Then:

```
python3 tools/check.py 06-02          # check one chapter (or: all)
python3 tools/check.py 06-02 --fill   # and write the real outputs into it
python3 tools/build.py                # build the website
python3 tools/selftest.py             # after changes to tools/ or ui-kit/
```

## What is where

| Path | Content |
|---|---|
| `content/*.md` | the chapters: the only source |
| `html/`, `code/` | the website and the programs, both made from `content/` |
| `PROGRESS.md` | the tracker: outline, next step, decisions, terms taught, sources |
| `COVERAGE.md` | which topics belong to which chapter |
| `SPEC.md` | the full brief of the book |
| `CLEARUP.md` | how Parts 1 to 9 were reviewed and made clearer |
| `ui-kit/` | the design, the chapter format (`KIT.md`) and the style of writing (`VOICE.md`) |
| `tools/` | the scripts that check and build the book |
| `my-work/` | the reader's own exercises: never write here |

The fonts Inter and JetBrains Mono in `ui-kit/fonts/` are under the SIL Open Font License.
