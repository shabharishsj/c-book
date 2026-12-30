# Clear-up of Parts 1 to 9

Asked for on 2026-12-30: go through all finished chapters, one by one, so that they are easy to
understand. Redo every diagram on the way in the approved "version A" style.
Tick a chapter only when it is committed. The number in brackets is how many diagrams it has now.

## Step 0: build the new look (DONE 2026-12-30; point 6 stays open)
Approved by the reader, light and dark: `ui-kit/samples/flow.html` and `ui-kit/samples/memory.html`.
Open them in a browser. The colours and sizes are in the <style> of each file.
1. **Flow diagrams.** Change how build.py draws `flow` blocks, not the 111 blocks themselves:
   - from top to bottom, one column, with real lines; a question sends its other answer to the right.
   - start: grey. Question: soft blue, round. Bad end: soft red. Good end: soft green. "yes" and
     "no" in blue on the arrows. Diagrams without a right or wrong end use only grey and blue.
   - the format needs a way to mark good and bad ends. Diagrams with loops or two starts may need
     a small change by hand. A question must appear only once, not at the end of one row and the
     start of the next.
   - no sideways scrolling at 375px. The colours --good-t, --bad-t, --heap and --heap-t are new.
2. **Memory block.** A new block type for 07-01, 07-05 and 07-06 (they use grey `layers` rows now).
   Stack is always blue, heap always orange, everything static grey. "Grows down", "grows up",
   and arrows from code to its place. In 07-02, also an arrow from `p` in the stack to its bytes.
3. **Everything visual gets the same style** (the reader's rule, 2026-12-30: "any kind of visual
   representation should follow version A"): the `layers` that stay, `timeline`, the `memory-diagram`
   tables with their arrows, `step-through`, the `bits` playground, and pictures drawn with
   characters in plain text blocks (redraw those as real diagrams). Not program output or code. Same soft fills, thin outlines,
   dark arrows, and the same meaning of the colours: blue question or stack, orange heap, grey
   neutral, red wrong, green right. New types follow it, too. The style is in build.py and
   style.css, so Part 10 and all later parts get it as well.
4. Document all of it in KIT.md (its Design section still says: one accent, no tints). Commit before, then
   selftest, check all chapters, look at the pages in light, dark and at phone width, commit.
5. Show the reader 10-03 and 07-01 as real pages, and one page with a `memory-diagram` (06-02).
6. Later, when a chapter needs them: an **array strip** (boxes in a row with markers such as low,
   middle, high) and a **message diagram** (who sends what to whom, from top to bottom, for example
   the router story in 10-08). Make one sample of each and show it before using it in the book.

## For each chapter
1. Read it. Clear up what fails the "Clear comes before short" rule in VOICE.md. The target is the
   clearness of Part 10, which the reader approved. VOICE.md names passages to use as a model.
2. `build.py --reader-view ID`, copy it to tools/tmp/reader-ID.md, and send it to a fresh newbie. In the
   request: first read .claude/agents/newbie.md, then the reader view; list only the terms that
   are taught *before* this chapter (PROGRESS.md, Terms taught).
3. Fix everything under STUCK. Fix SMALL where it is quick. Fix the explanation, not just a word.
4. Diagrams: redo the old ones, and add one wherever a picture helps: where something is, what
   happens in which order, how something changes, a story with several steps. No quota.
5. Check with --fill, build, tick it here, commit ("Clear up 01-01"). Then go on to the next one.
- Part 1 took about 1 review of 1 minute for each chapter, and most of the time went into the repairs. One review at a time. (Whether four may run side by side was asked, and not clearly answered.)
- Several chapters in one session are fine. Note the time for the first ones, and tell the reader.
- Never drop a topic. Verify any new fact in a true story with a web search.

## State of the work
Parts 1 to 5 are finished, and 06-01. Already improved by the writer (new diagrams, stories step by step), but **not
yet reviewed by the newbie**: 06-02 to 06-99, all of Part 7, all of Part 8, and all of Part 9. For these, begin with
step 2 of "For each chapter". In 09-06 to 09-99, only the diagrams are new: read the stories and explanations once
more as a writer when you fix a chapter. After Part 9: the missing diagrams of Part 10, then 11-01.
Traps in diagrams: a question box must end with a question mark; a box or a row label must not begin with "1. ".

## What the reviews of Part 1 found most often
- A step that the reader must do, but that nobody names: save, compile, make the folder, go there.
- A word in a real message that is not explained, or that differs on the reader's computer ("line 3").
- An exercise that does not say which version the script checks, or gives no reason for what it asks.
- A story that says "something went wrong" instead of what. Numbered steps with the cause helped most.

## Traps found in Part 10
- `--fill` does not refresh outputs marked varying-output: blank them first.
- After --fill, read the values of each step-through. The debugger can stop in another call.
- No backticks in the options of a block: everything after it is then read wrongly.
- Check all chapters in the background with `xargs -P 8` (16 cores): about 90 seconds. One check already
  uses 8 threads, so more jobs do not help.
- A flow box that was written twice on purpose is now one box. Look at each drawn diagram once.

## After Part 9
Part 10 has clear text already. Only its diagrams are missing: 10-06 (qsort walking out of the
array, binary search), 10-08 (the router story), 10-10 (the `%n` attack), 10-05 (shuffling),
10-04 (rounding on a line), 10-11 (has no flow diagram). Then go on with 11-01.

## Checklist
- [x] 01-01-your-first-program (1)
- [x] 01-02-set-up-your-computer (2)
- [x] 01-03-the-terminal (1)
- [x] 01-04-how-computers-run-programs (2)
- [x] 01-05-reading-error-messages (1)
- [x] 01-06-binary-and-hex (1)
- [x] 01-07-how-to-think-through-a-problem (1)
- [x] 01-08-the-story-of-c (1)
- [x] 01-99-wrap-up (1)
- [x] 02-01-variables-and-int (1)
- [x] 02-02-comments-names-and-layout (1)
- [x] 02-03-printing-with-printf (1)
- [x] 02-04-arithmetic (1)
- [x] 02-05-numbers-with-a-decimal-point (1)
- [x] 02-06-characters (1)
- [x] 02-07-true-false-and-comparing (1)
- [x] 02-08-when-c-makes-no-promise (1)
- [x] 02-99-wrap-up (1)
- [x] 03-01-making-decisions-with-if (1)
- [x] 03-02-combining-conditions (1)
- [x] 03-03-reading-input-with-scanf (1)
- [x] 03-04-choosing-with-switch (1)
- [x] 03-05-repeating-with-while (1)
- [x] 03-06-counting-with-for (1)
- [x] 03-07-nested-loops-break-continue (1)
- [x] 03-08-loops-you-can-trust (1)
- [x] 03-99-wrap-up (1)
- [x] 04-01-writing-functions (1)
- [x] 04-02-prototypes-and-copies (1)
- [x] 04-03-scope-and-lifetime (1)
- [x] 04-04-small-functions-and-assert (1)
- [x] 04-05-recursion (1)
- [x] 04-06-integer-types-and-limits (1)
- [x] 04-07-how-integers-are-stored (1)
- [x] 04-08-integer-conversions (2)
- [x] 04-09-safe-conversions (1)
- [x] 04-10-order-in-expressions (1)
- [x] 04-11-values-and-constants (1)
- [x] 04-12-bitwise-basics (1)
- [x] 04-13-how-floating-point-works (1)
- [x] 04-14-strange-floating-point-values (1)
- [x] 04-15-storage-durations (1)
- [x] 04-99-wrap-up (1)
- [x] 05-01-find-your-crash (1)
- [x] 05-02-arrays (2)
- [x] 05-03-arrays-and-functions (2)
- [x] 05-04-grids (2)
- [x] 05-05-strings (2)
- [x] 05-06-strings-by-hand (2)
- [x] 05-99-wrap-up (1)
- [x] 06-01-addresses-and-pointers (2)
- [x] 06-02-the-swap-example (3)
- [ ] 06-03-pointer-arithmetic (2)
- [ ] 06-04-arrays-versus-pointers (2)
- [ ] 06-05-const-correctness (1)
- [ ] 06-06-pointers-to-pointers (3)
- [ ] 06-07-reading-declarations (1)
- [ ] 06-08-function-pointers (1)
- [ ] 06-09-void-pointers (1)
- [ ] 06-10-string-functions (1)
- [ ] 06-11-memory-functions (2)
- [ ] 06-12-building-and-splitting-strings (1)
- [ ] 06-13-safe-input (1)
- [ ] 06-14-unicode-and-utf-8 (1)
- [ ] 06-15-wide-characters (1)
- [ ] 06-99-wrap-up (1)
- [ ] 07-01-how-memory-behaves (2)
- [ ] 07-02-dynamic-memory (1)
- [ ] 07-03-growing-memory-safely (1)
- [ ] 07-04-ownership-and-memory-bugs (1)
- [ ] 07-05-the-stack-up-close (2)
- [ ] 07-06-how-a-heap-works (2)
- [ ] 07-07-alignment (2)
- [ ] 07-08-virtual-memory-and-cache (2)
- [ ] 07-99-wrap-up (1)
- [ ] 08-01-structs (2)
- [ ] 08-02-structs-in-functions (2)
- [ ] 08-03-clean-initialising-and-names (1)
- [ ] 08-04-enums-and-flags (1)
- [ ] 08-05-unions (2)
- [ ] 08-06-struct-layout (1)
- [ ] 08-07-bit-fields (1)
- [ ] 08-08-hiding-the-details (3)
- [ ] 08-09-flexible-members-and-container-of (2)
- [ ] 08-10-memory-pools (2)
- [ ] 08-99-wrap-up (1)
- [ ] 09-01-how-a-compiler-works (2)
- [ ] 09-02-what-the-optimiser-may-do (1)
- [ ] 09-03-how-the-build-works (1)
- [ ] 09-04-symbols-and-linking (1)
- [ ] 09-05-loading-a-program (2)
- [ ] 09-06-inline-functions (1)
- [ ] 09-07-header-files (1)
- [ ] 09-08-headers-in-bigger-programs (2)
- [ ] 09-09-sharing-names-between-files (1)
- [ ] 09-10-macros (1)
- [ ] 09-11-clever-macros (1)
- [ ] 09-12-conditional-compilation (1)
- [ ] 09-13-designing-modules (1)
- [ ] 09-14-making-libraries (1)
- [ ] 09-15-errno-and-reporting-errors (1)
- [ ] 09-16-reading-and-writing-files (1)
- [ ] 09-17-buffering (1)
- [ ] 09-18-binary-files-and-positions (1)
- [ ] 09-19-saving-data-that-travels (1)
- [ ] 09-20-arguments-and-environment (1)
- [ ] 09-99-wrap-up (2)
