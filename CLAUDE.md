# C book: working rules

An interactive C book, beginner to firmware. SPEC.md is the full brief and wins over
this file.

## When I say "Continue the book"
Read, in this order: PROGRESS.md, ui-kit/KIT.md, ui-kit/VOICE.md (if it exists), SPEC.md
from the top down to (not including) COVERAGE, and this chapter's lines in COVERAGE.md
(search for its ID, e.g. `06-02 |`). Then do the Next step in PROGRESS.md.
"Continue the book" is NOT approval. If Next step says "waiting for approval", show the
summary and ask again.

## Key rules
- content/*.md is the only source of truth. Never hand-edit code/ or html/.
- Never write to my-work/: it belongs to the reader.
- Never type program output by hand. Leave it blank and run the check script with --fill.
- Teach before using. Default C17: -std=c17 -Wall -Wextra -Wpedantic.
- Say when behaviour is undefined, unspecified or implementation-defined.
- Mark anything that could not be run "NOT TESTED" and say why. SKIPPED is not PASS.
- Unsure of a fact? Say so. Never guess.
- Never drop or shorten a topic. Split the chapter instead (add a letter: 07-02b).
- One chapter per session. No sub-agents except newbie. No chapter text in chat.
- Never run sudo. Never git push. Commit just before each STOP and before any change to
  tools/ or ui-kit/. After changing tools/, check all chapters.
- At each STOP: 3-line report, then tell me exactly what to type next.

## Per chapter
write .md section by section -> check --fill -> newbie review -> senior fixes -> check
-> build -> update PROGRESS.md and COVERAGE.md -> commit -> report -> STOP

## Where things are
content/ source | code/ extracted C | html/ website | ui-kit/ design, KIT.md, VOICE.md
tools/ scripts, sample/, tmp/ (ignored), .venv/ (ignored) | my-work/ reader's files
PROGRESS.md outline, next step, decisions | COVERAGE.md topic checklist
CLEARUP.md the clear-up of Parts 1 to 9: steps, traps, checklist

## Commands
Tools run inside WSL (Ubuntu); git runs on Windows. Formats and options: ui-kit/KIT.md.
- wsl -- python3 tools/check.py 06-02 [--fill]     (or: all, or a path)
- wsl -- python3 tools/build.py [--reader-view 06-02]
- wsl -- python3 tools/try.py 06-02 3
- wsl -- python3 tools/selftest.py                 (after any change to tools/ or ui-kit/)
