# For AI agents

The working rules are in `CLAUDE.md`. They hold for every agent, not only for Claude.

1. Read `CLAUDE.md`, and then the files that it names: `PROGRESS.md` (start with "Next step"),
   `ui-kit/KIT.md`, `ui-kit/VOICE.md` and `SPEC.md`.
2. Set up the tools as described in `README.md`. On Linux, leave out the `wsl --` in front of the commands.
3. Change only `content/*.md`. `html/` and `code/` are made from it by the scripts.
4. Never type the output of a program by hand. Leave the block empty, and run `check.py ID --fill`.
5. Before you commit a chapter: check it, build the site, and update `PROGRESS.md` and `COVERAGE.md`.
6. The review by a beginner is described in `.claude/agents/newbie.md`. Without sub-agents, do it
   yourself in a separate pass, with only the text from `build.py --reader-view ID`.
