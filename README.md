# An interactive C book, from zero to firmware

A book for people who have never programmed. It explains C step by step, with diagrams, exercises,
quizzes and true stories. Every program and every output in it is checked by a script.

**Read it:** download the repository and open `html/index.html` in a browser. It works offline.

**State:** 119 of 269 planned chapters are finished (Parts 1 to 10 of 19). The next one is 11-01.
`PROGRESS.md` always has the current state.

## What is where

| Path | Content |
|---|---|
| `content/*.md` | the chapters: the only source. Change the book here |
| `html/` | the website, built from `content/`. Never edit it by hand |
| `code/` | the programs, extracted from `content/`. Never edit them by hand |
| `PROGRESS.md` | the tracker: outline, next step, decisions, feedback, terms taught, sources |
| `COVERAGE.md` | which topics belong to which chapter |
| `SPEC.md` | the full brief of the book |
| `CLAUDE.md`, `AGENTS.md` | working rules for AI agents |
| `CLEARUP.md` | how Parts 1 to 9 were reviewed and made clearer |
| `ui-kit/` | the design, the format of the chapters (`KIT.md`) and the style of writing (`VOICE.md`) |
| `tools/` | the scripts that check and build the book |
| `my-work/` | the reader's own exercises. Scripts and agents never write here |

## Set it up for working on it

You need Linux (or Ubuntu in WSL on Windows) with `gcc`, `gdb`, `valgrind` and Python 3. The versions
in use are listed in `PROGRESS.md`. Other versions of GCC print some messages differently, and the
check then reports a difference. Run this once:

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

The fonts Inter and JetBrains Mono in `ui-kit/fonts/` are under the SIL Open Font License.
