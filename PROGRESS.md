# Progress

## Next step
**The book is finished: 270 pages, all reviewed.** There is no next chapter. "Continue the book" now means: ask the reader what
should be improved.
- Final check on 2026-12-31: all 270 chapters pass check.py, the selftest passes, 3518 links in html/ work, and all 857 topics of
  COVERAGE.md are "reviewed". What was not run is in "Untested items".
- After a change to a chapter: check.py ID, build.py, commit. Push only when the reader asks for it.
- Consoles of Parts 19 and 20 need the FreeRTOS source in FreeRTOS-LTS/ (ignored by git); they find it as $FREERTOS.
- Thermostats: 11 in 16-99, 12 in 17-99, 13 in 18-99, 14 in 19-99, 15 in 20-99. The final project (fridge guard) is in 21-01.

### To do
The reader wants to go on with these in the week from 2027-01-04. When they say "Continue the book", show this list and ask where
to begin. Delete what is done.
1. **Licence:** there is none, so nobody may reuse anything. Suggested: MIT for the programs, CC BY 4.0 for the text. The reader must choose.
2. **Note in 17-99, 18-99 and 19-99:** their keeper.c has the saving mistake that 20-99 reveals. One sentence with a link for those who
   copy the code, without giving the story away.
3. **Real beginners:** let two or three people read Parts 1 to 3, and write down where they get stuck. So far, only an AI played the beginner.
4. **Small comforts on the site:** a short explanation when pointing at a glossary word; a link beside each heading; the reading time at the
   top of a chapter; arrow keys left and right for the previous and next chapter.
5. **A real board:** the firmware chapters ran only in QEMU. If the reader has an STM32 board, try the first examples on it.
6. **True stories:** some rest on search results only ("seen in a search" in the list of sources). Read the originals, and correct details.

Not wanted for now: saving the progress to a file (not chosen on 2027-01-01). Advised against: more chapters, a PDF.

## Approvals and feedback
- 2027-01-01: The tables blended into the background. From four samples (ui-kit/samples/tables.html) chose A, the coloured header, and wanted fewer line breaks in the cells: columns should grow instead.
- 2027-01-01: Asked for a tab icon and link previews now, and for the other ideas as a to-do list for the next week.
- 2027-01-01: Of the suggested improvements for the site, chose search, "continue where you stopped" and routes that one can follow. Not chosen: saving the progress to a file. Asked for a short, minimal README with the link to the website.
- 2026-12-31: "Finish the book. I am going to sleep.": all remaining chapters, the final project, the appendices and the final check in one session, each page checked, reviewed and committed on its own. Not pushed.
- 2026-12-31: "continue finishing part 19 as much as you can", with the source of FreeRTOS in FreeRTOS-LTS/: several chapters in a row, each one checked, reviewed and committed on its own.
- 2026-12-31: "finish any pending items and complete chapter 18": all of Part 18 written in one session, each chapter checked, reviewed and committed on its own.
- 2026-12-31: "Finish chapter 17": all of Part 17 written in one session, each chapter checked, reviewed and committed on its own.
- 2026-12-31: "complete the chapter 16": 16-12, 16-13 and 16-99 written in one session, each one checked, reviewed and committed on its own.
- 2026-12-31: Wanted more colourful pages with character. Approved after a trial: a colour for each part, coloured boxes, and three themes: White, Warm, Dark. Rejected: a warm dark theme, streaks, animations, pop-ups.
- 2026-12-31: "Continue the book, I am going to sleep. keep going until you hit your limit": several chapters in a row from 14-01 on, each one checked, reviewed and committed on its own. Not pushed.
- 2026-12-31: Asked for the data types and specifiers in the basics, and a link to a complete list. Agreed: overviews added to 04-06, 04-11, 04-13 and 04-15, and a new chapter 13-23 as the last one before the wrap-up. No appendix for it. 13-23 is also in the firmware route.
- 2026-12-31: "complete chapter 13 fully and then stop": 13-17 to 13-99 written in one session, each one checked, reviewed and committed on its own.
- 2026-12-30: After Part 1 of the clear-up: "keep continuing until the usage limit is hit".
- 2026-12-30: "Continue the book, do several chapters in a row": the new diagrams and the clear-up of Part 1.
- 2026-12-30: Diagrams: did not notice the flow diagrams, because they blend into the background. Chose
  "version A, soft colours" (blue questions, red and green ends) and liked the memory block (blue
  stack, orange heap). Any kind of visual representation follows this style.
  This replaces "do not add more colour" for visuals only. Samples: ui-kit/samples/.
- 2026-12-30: Finds the explanations in Part 10 clear now. Use them as the example for Parts 1 to 9.
- 2026-12-30: Asked to review all earlier chapters one by one, and to redo their diagrams: CLEARUP.md.
- 2026-12-30: Reviewing took too long. The newbie now separates STUCK (always fix) from SMALL (fix if quick),
  and the writer checks the draft with the list in VOICE.md first.
- 2026-12-30: Wants to understand rather than read compressed text. The rule is in ui-kit/VOICE.md.
- 2026-12-30: Found the opening story of 10-07 hard to understand (who entered what?). In stories, say who
  does what, and show the numbers. Rewritten with a small table.
- 2026-12-30: "Finish Part 10 completely": 10-07 to 10-99 written in one session.
- 2026-12-30: After 09-19: "do several chapters in a row". Same rule: each one checked, reviewed
  and committed on its own.
- 2026-12-30: "Keep performing your work until we hit the usage limit": several chapters in a row are
  allowed in that session, each one checked, reviewed and committed on its own.
- 2026-12-30: Outline and design plan (step 2) approved, no changes asked for.
- 2026-12-30: After seeing the kit on a 1440p monitor, asked for the wide-window layout: 20px
  text (this replaces SPEC.md's 17-18px in windows of 1600px or more), wider code and
  activities, and an "On this page" list.
- 2026-12-30: Chose a blue accent (clear, slightly violet) instead of teal, with a layout in the
  style of the "Creatica" course mockup: raised page, side cards, numbered chapters.
- 2026-12-30: Tried brighter colours (tinted boxes, coloured section numbers, solid diagram
  shapes) and rejected them as ugly. Keep the calm blue design; do not add more colour.
- 2026-12-30: Asked for a more modern, minimalist design of my own making. This replaces the
  Creatica-style panel and cards: flat page, text-only side columns, line icons, blue accent.
- 2026-12-30: Liked the minimal design. Font looked off (now Segoe UI with Consolas, normal
  letter spacing) and the sides were wasted (now wider, with output beside the program).
- 2026-12-30: Chose Inter (with JetBrains Mono for code) and approved downloading it. The files
  are kept in ui-kit/fonts/, so the book still works offline.
- 2026-12-30: Preferred the page at 90% browser zoom, with slightly smaller text. Now built in:
  in windows of 1600px or more everything is 10% smaller than before, and text is 16-17px. This
  replaces the 20px text above and SPEC.md's 17-18px. Code blocks look as they did at 90%.
- 2026-12-30: Liked optional extras such as the XOR swap in [Deeper] and [Expert] sections.
- 2026-12-30: Disliked text that stopped short of the code panel and code split over two lines.
  Text is now a little wider and ends at the same edge as the program below it.
- 2026-12-30: Approved step 3b (Chapter 1 and the swap pilot), no changes asked for. The style is
  saved in ui-kit/VOICE.md.
- 2026-12-30: Asked to remove the warm-up questions: every page starts with its actual content.
  Good questions go in the end quiz of the chapter they are about. SPEC.md, KIT.md, the scripts,
  01-03 and the pilot were changed to match.
- 2026-12-30: Really liked the Steam story in 01-03. Wants history and real events in all other
  chapters wherever possible, for example in a fun box. The rule is in SPEC.md, CHAPTER TEMPLATE.
- Permission rules for the check and build scripts: suggested, not yet approved.

## Decisions
- 2027-01-01: tables, style A (KIT.md, Design). Measured over all 270 pages: in a window of 1900 pixels 5 % of the cells wrap (before: 14 %), at 1300 pixels 14 % (before: 18 %). Tables that scroll sideways: none at 1900, two at 1300 (01-03, 04-12), and 144 of 1045 on a phone.
- 2027-01-01: search, continue and routes (KIT.md, Design). The place where the reader stopped has its own key in the browser, so that a second tab cannot overwrite ticks. Tested with the real book: 1014, 1280 and 375 pixels, light and dark, over http and from disk (Edge), mouse and keyboard.
- 2027-01-01: the website is published by GitHub Pages on every push: shabharishsj.github.io/c-book (.github/workflows/static.yml). So a push is public at once.
- 2026-12-31: full check, four chapters at a time. One failure, a real mistake: the lamp firmware of 20-05 switched its receiver off while answering, so a character could get lost on a busy computer. Corrected, and told in the chapter. After that, 48 runs under load without a failure; the benches of 20-99 and 21-01 ran 6 and 12 times in parallel.
- 2026-12-31: the nine appendices were reviewed together by one newbie, because they are tables without stories or exercises. About 45 rows were corrected.
- 2026-12-31: README.md: all parts are ready, 270 chapters.
- 2026-12-31: Browser check of Part 20: all links work, no page is wider than the window at 375 pixels (20-99, 20-07 looked at), the drawings were looked at in the dark theme.
- 2026-12-31: the inspection in 20-99 found a real mistake in keeper.c of thermostats 12 to 14 (17-99, 18-99, 19-99): an entry that cannot be read counted as empty, so a save could be skipped with true as the answer. It stays in the old chapters on purpose, because 20-99 tells its story; corrected in version 15.
- 2026-12-31: 20-07 uses the library coreJSON from FreeRTOS-LTS/ as its example (consoles with needs="FreeRTOS", reached as $FREERTOS/../coreJSON).
- 2026-12-31: 19-13 had a code block that was not closed properly (text directly behind the closing ```), so part of the page was shown as code. Corrected. No other chapter has this.
- 2026-12-31: thermostat 14 is in 19-99 (code/19-99-wrap-up); its parts run on the PC without tasks and on the chip as FreeRTOS tasks. Drawings of Part 19 were looked at in the browser; in timelines, short pieces lose their labels, so draw them in steps, not to scale.
- 2026-12-31: the FreeRTOS source (LTS 202604) stays out of git: .gitignore. tools/booklib.py: consoles get $FREERTOS, and `needs="FreeRTOS"` skips them without it. Selftest and all 239 chapters passed (six of them only when run alone, because the computer was busy).
- 2026-12-31: --fill does not refresh the output of a console block with match= as long as the pattern still fits. After changing such an example, empty its output first, then --fill. (Done for 11-02 to 12-05; one output in 12-05 was out of date.)
- 2026-12-31: tools/booklib.py: core dumps are still off in the checks, but a chapter may switch them on with `ulimit -c` (needed for 12-03). The selftest and all 134 chapters passed.
- 2026-12-31: check.py records whatever a console block prints, also an error. So read all outputs after --fill, and compare the output of each solution with the text of its exercise. In Part 11, four mistakes were found only in this way.
- 2026-12-31: Console blocks with CMake need `setup="export CLICOLOR=0"` (otherwise colour codes are recorded). For Ninja, `CMAKE_BUILD_PARALLEL_LEVEL=1` keeps the order of the lines. Examples with Git set GIT_CONFIG_GLOBAL and fixed dates.
- 2026-12-30: Two wrong statements about C23 corrected. C23 fixed two's complement for *storing*, but (1) converting a value that
  does not fit into a signed type is still implementation-defined (02-08), and (2) `<<` of a negative number is still undefined
  (04-12). Source: open-std.org WG14 issues c23/issue1063 and issue1067. The rules differ from C++20.
- 2026-12-30: tools/diagrams.py draws all diagrams. It arranges a flow block by itself (KIT.md, Diagrams), so the 111
  old blocks stayed as they were, apart from [good]/[bad] marks. Arrows written `-->` (Parts 8, 9) were not understood
  before, and those diagrams were shown as one long box. Now they are right.
- 2026-12-30: New block memory-map, used in 07-01, 07-05 and 07-06.
- 2026-12-30: Parts 2-4 in two passes. Pass 2 (limits, representation, conversions,
  evaluation order, bitwise, floating-point detail, storage durations) is taught after
  functions, so it takes numbers 04-06 to 04-15.
- 2026-12-30: String and memory functions, safe input, Unicode and wide characters come
  after pointers, so they are 06-10 to 06-15.
- 2026-12-30: Variadic functions moved from Part 13 to 10-10, because the vprintf family
  needs them. ThreadSanitizer moved from Part 12 to 13-11, next to data races.
  aligned_alloc is in 07-07 with alignment. Memory pools are 08-10, after structs.
- 2026-12-31: Git commits carry the name of the owner, Shabharish S J, with the private GitHub address (.git/config). Before: "C Book".
- 2026-12-30: The scripts run in WSL Ubuntu; git runs on Windows. Files use LF endings.
- 2026-12-30: Recommended distribution is Ubuntu 26.04 LTS. Confirmed:
  GCC 15.2.0 and glibc 2.43.
- 2026-12-30: The reader view keeps normal outputs, because the text explains them. It hides
  outputs marked "predict", solutions, quiz answers, find-bug answers and reorder order.
- 2026-12-30: Good programs also run under Valgrind, because ASan and UBSan do not see
  uninitialised reads. -O0 and -O2 must print the same.
- 2026-12-30: Added tools/booklib.py (shared code) and tools/selftest.py (proves the scripts).
  Markdown library: mistune 3.4.0 in tools/.venv.
- 2026-12-30: Readers work in the book folder itself, opened in VS Code (on Windows through the WSL
  extension, on a Mac shared with a Multipass machine named cbook). Commands run in my-work/NN-NN.
- 2026-12-30: .claude/launch.json serves tools/tmp/html for browser checks, because the
  app's preview does not run scripts on pages opened from disk.

- 2026-12-30: step-through falls back to walking line by line with GDB's Python when a breakpoint misses
  a stop, because GDB stops only once at the condition of a loop.
- 2026-12-30: The reader found a passage confusing that the newbie review had passed. The review was too weak:
  no retelling, at most 10 points. Now (.claude/agents/newbie.md) it retells every story, marks each
  step it had to guess, and reports all doubts. On the old 10-07 it found 30 points in place of 10.
  All 12 pages of Part 10 went through it again. Parts 1 to 9 were reviewed only in the old way.
- 2026-12-30: After --fill, read the values of a step-through: the debugger can stop in another call.
- 2026-12-30: check.py now and then stopped with "Text file busy" (about 1 start in 7000). Copying a
  program and starting another one at the same moment are now kept apart by a lock in booklib.py.
  Several checks may run side by side: all 119 chapters, four at a time, take about 2 minutes.

## Tool versions (checked 2026-12-30)
Windows 11 with WSL 2, Ubuntu 26.04.1 LTS (default distribution). Nothing is missing.
| Tool | Version | Probe |
|---|---|---|
| gcc, g++ | 15.2.0 (real GCC) | C17 and -std=c23 programs compile |
| glibc | 2.43 | - |
| sanitizers | with GCC 15.2.0 | ASan and UBSan each caught a planted bug; TSan build runs |
| gdb, gdb-multiarch | 17.1 | batch mode, breakpoint and backtrace work |
| valgrind | 3.26.0 | clean program runs |
| make, cmake, ninja | 4.4.1, 4.2.3, 1.13.2 | version only |
| arm-none-eabi-gcc | 14.2.1 | newlib-nano program links for Cortex-M3 |
| qemu-system-arm | 10.2.1 | mps2-an385: a bare-metal program ran on 2026-12-31 (LEDs, UART0, semihosting exit) |
| clang-tidy, clang-format | 21.1.8 | version only |
| cppcheck, strace | 2.19.0, 6.19 | version only |
| Python | 3.14.4 in WSL, venv works; 3.12.10 on Windows | - |
| Git | 2.56.0 on Windows | commits |
| Claude Code | 2.1.358 | supports omitClaudeMd; newbie agent is loaded |

## Sources of true stories
- 21-01, 1,900 doses of vaccine, VA hospital in Boston (Jamaica Plain), January 2021, the alarm did not trigger (seen in a search): nbcnews.com, cbsnews.com/news/1900-covid-vaccine-doses-spoiled-boston-va-hospital, bostonglobe.com of 22 January 2021
- 20-08, Daniel Stenberg, httpget by Rafael Sagula and curl, 1996 (seen in a search): curl.se/docs/history.html, everything.curl.dev/project/started.html
- 20-07, number format of JSON: ECMA-404 (general knowledge, and the behaviour of coreJSON 3.3.1)
- 20-07, John Lions, Commentary on Unix, 6th edition, printed in 1996 (seen in a search; years of the first booklet differ, 1976 or 1977): en.wikipedia.org/wiki/A_Commentary_on_the_UNIX_Operating_System, salon.com/test2/1999/11/30/lions_2
- 20-06, Mytkowicz and others, Producing Wrong Data Without Doing Anything Obviously Wrong, ASPLOS 2009 (general knowledge, not read again)
- 20-06, Knuth on premature optimisation: Structured Programming with go to Statements, 1974 (general knowledge, not read again)
- 20-05, GitLab, 31 January 2017, backups that failed silently (page read): about.gitlab.com/blog/postmortem-of-database-outage-of-january-31
- 20-04, Hubble, null corrector, 1.3 mm, two other devices that were not believed (seen in a search): NASA report of 1990, ntrs.nasa.gov/citations/19910003124, science.nasa.gov/mission/hubble/overview/hubbles-mirror-flaw
- 20-03, netstrings, Bernstein, 1997: cr.yp.to/proto/netstrings.txt (general knowledge, not read again)
- 20-03, Mirai, 62 pairs of passwords, Dyn on 21 October 2016 (seen in a search): krebsonsecurity.com/2016/10/source-code-for-iot-botnet-mirai-released, en.wikipedia.org/wiki/Mirai_(malware)
- 20-03, CWE Top 25 of 2025, places 5 to 9 (seen in a search): cwe.mitre.org/top25/archive/2025/2025_cwe_top25.html
- 20-02, the Obfuscated C contest, 1984, Noll and Bassel, winner Mullender and van Renesse (page read): ioccc.org/1984/mullender/index.html
- 20-01, TODO and 4,000 computers, and the numbers 92, 35 and 58 percent: Yuan and others, OSDI 2014, "Simple Testing Can Prevent Most Critical Failures" (paper read: figures 5 and 9, findings 10 and 11): eecg.utoronto.ca/~stumm/Papers/Yuan-OSDI-14.pdf
- 20-01, adb and setuid, August 2010 (search results only, the original report was not read): androidvulnerabilities.org/vulnerabilities/RageAgainstTheCage_adb.html. That GCC warns for setuid: /usr/include/unistd.h (glibc 2.43)
- 19-13, MISRA, first edition 1998; Boogerd and Moonen, Delft, 2008, 29 of 72 rules without a true positive (seen in a search, the numbers through Wikipedia): repository.tudelft.nl/record/uuid:646de5ba-eee8-4ec8-8bbc-2c188e1847ea, en.wikipedia.org/wiki/MISRA_C. 143 rules and 16 directives of the edition of 2012, the edition of 2025: general knowledge.
- 19-12, JTAG, group founded 1985, boards that could no longer be tested with needles, IEEE 1149.1 in 1990 (seen in a search): en.wikipedia.org/wiki/JTAG, semiengineering.com/knowledge_centers/standards-laws/standards/ieee-1149.
- 19-11, PlayStation 3, fail0verflow, 27C3 in Berlin, December 2010, same random number in ECDSA (seen in a search): fahrplan.events.ccc.de/congress/2010/Fahrplan/attachments/1780_27c3_console_hacking_2010.pdf, games.slashdot.org/story/10/12/29/204253. Cyber Resilience Act, fully from December 2027 on: general knowledge.
- 19-10, LockState, 7 or 8 August 2017, firmware of the 7000i sent to about 500 locks 6000i (seen in a search): theregister.com/2017/08/11/lockstate_bricks_smart_locks_with_dumb_firmware_upgrade, threatpost.com, bitdefender.com/blog/hotforsecurity/smart-locks-receive-bad-update-hundreds-taken-offline.
- 19-09, bootstrap, switches at the front of the PDP-8: general knowledge.
- 19-08, canaries in mines, John Scott Haldane, 1890s, used in Britain until 1986; StackGuard, Crispin Cowan, 1998: general knowledge.
- 19-07, Los Angeles, 14 September 2004, about 800 aircraft, forgotten restart, later a software change that resets the counter (seen in a search): spectrum.ieee.org/lost-radio-contact-leaves-pilots-on-their-own, npr.org/2004/09/16/3920635. Counting down from 2 to the power of 32 milliseconds (49.7 days) and the mobile phones: general knowledge.
- 19-06, Mars Pathfinder, July 1997, Glenn Reeves of JPL, less than 18 hours, inheritance switched on (seen in a search): cs.cornell.edu/courses/cs614/1999sp/papers/pathfinder2.html, cs.unc.edu/~anderson/teach/comp790/papers/mars_pathfinder_long_version.html. Restarts seen before the start, "test what you fly": general knowledge from the same letter.
- 19-05, Agner Krarup Erlang, telephone company of Copenhagen, 1909, and the average of 9 and 99 customers (M/M/1): general knowledge.
- 19-04, C. L. Liu (MIT) and James Layland (JPL), Journal of the ACM, January 1973, 16 pages, the limit of 69 percent (seen in a search): cis.upenn.edu/~lee/07cis505/Lec/liu73scheduling.pdf, en.wikipedia.org/wiki/Rate-monotonic_scheduling. Audsley, about 1991: general knowledge.
- 19-03, FreeRTOS, Richard Barry, about 2003, to Amazon in 2017 (one source says 2016), MIT licence (seen in a search): aws.amazon.com/blogs/opensource/announcing-freertos-kernel-v10, electronicdesign.com (FreeRTOS now under the aegis of Amazon Web Services), archive.fosdem.org/2019/schedule/speaker/richard_barry. Zephyr: general knowledge.
- 19-02, Linus Torvalds, two tasks printing A and B, 1991 (seen in a search): gunkies.org/wiki/Linux_0.00, lkml.iu.edu/hypermail/linux/kernel/9606/0533.html. Modem and keyboard as the next two tasks: general knowledge (Just for Fun).
- 18-14, RISC-V, May 2010, Krste Asanović, Yunsup Lee, Andrew Waterman, three months (seen in a search): riscv.org/about, www2.eecs.berkeley.edu/Pubs/TechRpts/2014/EECS-2014-146.pdf. The table comes from general knowledge of the specifications. The MPU was tried in QEMU.
- 19-01, Tesla, recall 26V283, May 2026, 218,868 cars, up to 11 seconds after switching on (seen in a search): static.nhtsa.gov/odi/rcl/2026/RCLRPT-26V283-7135.pdf, tesla.com/support/recall-back-up-camera-feed. The 2.0 seconds, FMVSS 111, S5.5.3 (seen in a search): law.cornell.edu/cfr/text/49/571.111. PREEMPT_RT in Linux 6.12: general knowledge.
- 18-13, Guru Meditation, the Joyboard and the two numbers (seen in a search): en.wikipedia.org/wiki/Guru_Meditation. The story with the sitting developers is told as "the usual story".
- 18-12, Clementine, 7 May 1994, computer malfunction, thruster until the fuel was used up, 80 rpm (seen in a search): nasa.gov/history/30-years-ago-clementine-changes-our-view-of-the-moon, nssdc.gsfc.nasa.gov/planetary/clementine.html. Eleven minutes: one of the NASA pages. The unused watchdog comes only from a secondhand source (Wikipedia talk page, quoting an article by Jack Ganssle), and the text says so.
- 18-11, Jonathan Stone and Craig Partridge, "When the CRC and TCP checksum disagree", 2000, one packet in 1,100 to 32,000 (seen in a search): conferences2.sigcomm.org/sigcomm/2000/conf/abstract/9-1.htm, typeset.io. IBAN and 97, Peterson and Brown 1961, Hamming distances: general knowledge. Check values compared with gzip.
- 18-10, Doom, 1993, `fixed_t`, `FixedMul`, m_fixed.c, processors without FPU (seen in a search): sources.debian.org/src/doom/1.10-16/linuxdoom-1.10/m_fixed.c, odamex.net/wiki/Fixed-point. Jack Volder and CORDIC, 1959: general knowledge.
- 18-09, Michael Barr on the stack of the Toyota control unit, 94 against 41 percent, calls through pointers, about 350 library and assembly functions, recursion (seen in a search): homepage.cs.uiowa.edu/~tinelli/classes/181/Fall20/Papers/Barr13.pdf. 4096 bytes and the data beside the stack: general knowledge from the same testimony. Toyota disputes the conclusions.
- 18-08, the Atlas of Manchester and Ferranti, 1962, supervisor and extracodes: general knowledge. Everything else tried in QEMU, which imitates privileges, both stacks, SVC and PendSV.
- 18-07, Gary Kildall, Glenn Ewing of IMSAI and the BIOS of CP/M, 1976 (seen in a search): computerhistory.org/blog/gary-kildall-40th-anniversary-of-the-birth-of-the-pc-operating-system. Linux and Zephyr with tables of function pointers: general knowledge.
- 18-06, David Harel at Israel Aircraft Industries, December 1982, "What happens when this button is pressed?", page 389 (seen in a search): weizmann.ac.il/math/harel (Statecharts in the Making), cacm.acm.org/research/statecharts-in-the-making.
- 18-05, receive livelock, Jeffrey Mogul and K. K. Ramakrishnan, USENIX 1996, polling under high load (seen in a search): usenix.org/legacy/publications/library/proceedings/sd96/mogul.html. NAPI in Linux: general knowledge.
- 18-04, the article "DMA is not working on STM32H7 devices" with its two main reasons (seen in a search): community.st.com/s/article/FAQ-DMA-is-not-working-on-STM32H7-devices. Tearing and back buffers: general knowledge. The compiler really moves the write to the flag forward (GCC 14.2.1, -O2).
- 18-03, the blackout of 14 August 2003, the alarm program XA/21 of GE Energy, race condition found after about eight weeks in a million lines (seen in a search): theregister.com/2004/04/08/blackout_bug_report. Milliseconds, the loop and the years without the mistake: general knowledge from the same interview with Mike Unum.
- 18-02, the Atari 2600 from 1977, 128 bytes, 76 cycles per line, WSYNC: general knowledge. Lazy stacking: general knowledge about the Cortex-M4. The rest tried in QEMU.
- 18-01, the IRQ numbers of the PC, sound cards on 5 and 7, printer on 7: general knowledge. 12 and 6 cycles: manual of the Cortex-M3, general knowledge. All programs tried in QEMU, which has all 8 bits of priority.
- 17-99, Warren Johnson, his classroom and the electric thermostat, patent 1883 (seen in a search): johnsoncontrols.com/about-us/history/our-founder, en.wikipedia.org/wiki/Warren_S._Johnson. The interruptions are told by the company itself.
- 17-15, Harald Bluetooth, Jim Kardach and the name: general knowledge. CMD0 with 40 00 00 00 00 95, USB and BLE descriptors, PCIe BAR: general knowledge, the programs tried out on the PC.
- 17-14, Tesla, February 2021, 134,951 cars, 8 GB eMMC (seen in a search): static.nhtsa.gov/odi/rcl/2021/RCLRPT-21V035-4682.PDF, cnbc.com/2021/02/02. Cycles and times of flash and EEPROM: general knowledge.
- 17-13, the border of 64 KB in the first IBM PC (8237 with page registers): general knowledge. Everything tried out on the PC with a simulated controller.
- 17-12, Bosch and CAN, Detroit, February 1986 (seen in a search): can-cia.org/can-knowledge/can-history. The Jeep, Andy Greenberg, Charlie Miller and Chris Valasek, July 2015, 1.4 million (partly seen in a search, details general knowledge): wired.com. Error counters and the exception for a missing ACK: general knowledge.
- 17-11, the two wires in HDMI and VGA cables (EDID at 0x50), Philips, early 1980s: general knowledge. TMP105 and 24C02 tried in QEMU (bus at 0x4002a000, SCL cannot be read back there).
- 17-10, the controller of the Super Nintendo (12 buttons, latch, clock, 16 beats), SPI from Motorola, JEDEC ID EF4018: general knowledge. PL022 with loopback tried in QEMU.
- 17-09, the 8250, the broken queue of the 16550 and the 16550A, 1987 (seen in a search): en.wikipedia.org/wiki/16550_UART. Modbus 1979, RS-485: general knowledge. Driver tried in QEMU.
- 17-08, Émile Baudot and his five keys, 1870s, RS-232 levels, 11.0592 MHz: general knowledge. The wrong speed (Hello as FC FD FD FD FD): calculated and tried out. Driver tried in QEMU.
- 17-07, 44,100 = 60 x 245 x 3, PCM adaptors and video recorders (seen in a search): en.wikipedia.org/wiki/PCM_adaptor, en.wikipedia.org/wiki/44,100_Hz. Everything else tried out on the PC.
- 17-06, Seiko Quartz Astron, 25 December 1969, 450,000 yen, 8192 Hz, 5 seconds per month (seen in a search): en.wikipedia.org/wiki/Astron_(wristwatch), museum.seiko.co.jp/en/knowledge/Quartz01. Errors of quartzes: general knowledge.
- 17-05, Sinclair X-10, December 1964 (seen in a search): en.wikipedia.org/wiki/Sinclair_Radionics, oldwww.nvg.ntnu.no/sinclair/audio/x-10.htm. That the transistors became hot between on and off: general knowledge about class D amplifiers.
- 17-04, the mouse of Douglas Engelbart with two wheels, ball mice: general knowledge. Everything else tried out on the PC.
- 17-03, the clock of the IBM PC, 14.31818 MHz / 12 / 65536 = 18.2: general knowledge. Dual timer, timer 0 and NVIC of the board: tried out in QEMU.
- 17-02, Jack Ganssle and 18 switches, up to 157 ms when released (seen in a search): ganssle.com/debouncing.htm. Everything else tried out on the PC and in QEMU.
- 17-01, Nick Holonyak, the visible red LED, 1962, "the magic one": general knowledge. The driver and the fake: tried out on the PC and compiled for Arm.
- 16-99, Voyager 1, November 2023 to April 2024 (seen in a search): science.nasa.gov/blogs/voyager/2024/04/04/engineers-pinpoint-cause-of-voyager-1-issue-are-working-on-solution, blogs.nasa.gov/voyager/2024/04, spectrum.ieee.org/voyager-1. Distance and time of travel: general knowledge.
- 16-13, DYSEAC and SEAC, 1954 (seen in a search): nvlpubs.nist.gov/nistpubs/sp958-lide/086-089.pdf; the truck, and the Linux counter that starts 5 minutes before the overflow (INITIAL_JIFFIES): general knowledge. Everything else tried out in QEMU with -icount shift=5.
- 16-12, Intel HEX, 1973, Intellec, paper tape (seen in a search): en.wikipedia.org/wiki/Intel_HEX. The BIN file of 536,870,916 bytes was really made once (513M); the check script limits files to 64 MB, so the chapter shows only readelf. Flash times and cycles, SWD, flash loader: general knowledge.
- 16-11, newlib and Cygnus Support, first GNU cross toolchains (seen in a search): en.wikipedia.org/wiki/Newlib; picolibc, Keith Packard, 2019 (seen in a search): github.com/picolibc. Cygwin and the business with support: general knowledge. Everything else tried out with newlib 4.6.0 (Ubuntu package), GCC 14.2 for Arm and QEMU 10.2.1.
- 16-10, the Linux kernel repairs unaligned accesses on Arm (read): kernel.org/doc/html/v6.10/arch/arm/mem_alignment.html. That older Arm processors could not do them: general knowledge. `__no_inline_not_in_flash_func`: flash.c of the Pico SDK (seen in a search only). Everything else tried out with GCC 14.2 for Arm and QEMU 10.2.1.
- 16-09, everything tried out with GCC 14.2 for Arm, binutils and QEMU 10.2.1.
- 16-08, everything tried out with GCC 14.2 for Arm and QEMU 10.2.1. ECC, CPACR, boot pins: general knowledge.
- 16-07, everything tried out with GCC 14.2 for Arm, binutils, gdb-multiarch and QEMU 10.2.1.
- 16-06, electricity, pull-ups, open-drain, levels: general knowledge. The table of pins is invented, in the style of an STM32F103.
- 16-05, two serial ports and the machine code: tried out with GCC 14.2 for Arm and QEMU. The excerpt in CMSIS style is modelled on the header of the STM32F103 (from memory, not copied).
- 16-04, the lost changes, the flag of the timer: tried out in QEMU. With `-icount shift=5`, QEMU counts instructions, and results with interrupts are the same on every run; without it, they depend on the speed of the PC. Use it for every example with interrupts.
- 16-03, widths of SysTick LOAD and UART CONTROL: tried out in QEMU. Bit-banding: general knowledge.
- 16-02, Busicom, Ted Hoff and the 4004 (read): en.wikipedia.org/wiki/Intel_4004; the first single-chip microcontroller: en.wikipedia.org/wiki/Microcontroller. Identity numbers, bus fault and counters: tried out in QEMU. Clock numbers of the STM32F103: general knowledge.
- 16-01, registers of the board mps2-an385: tried out in QEMU 10.2.1 (LEDs 0x40028000, 100 Hz counter 0x40028014); names as in Arm's Application Note AN385 (not read, only named).
- 15-99, the heating in Lappeenranta, October and November 2016: theregister.co.uk/2016/11/09/finns_chilling_as_ddos_knocks_out_building_control_system, privacyinternational.org/examples/858, seclists.org/dataloss/2016/q4/140 (search results; the reports differ about how long it lasted, so the chapter does not say)
- 15-14, ARM and Linus Torvalds, spring 2011: "ARM wrestling", Jonathan Corbet, LWN, 6 April 2011 (read): lwn.net/Articles/437162/. The rest: kernel documentation and general knowledge.
- 15-13, Counter-Strike, Minh Le and Jess Cliffe, 1999 (read): en.wikipedia.org/wiki/Counter-Strike_(video_game). That the rules of Half-Life were in a library of their own: general knowledge (its published SDK).
- 15-12, line discipline, termios, timers: man pages and tried out with pseudo-terminals.
- 15-11, "The C10K problem", Dan Kegel, with cdrom.com and its 10,000 clients in 1999 (read): kegel.com/c10k.html
- 15-10, the flood of Netgear routers, 14 May 2003, Dave Plonka (read): pages.cs.wisc.edu/~plonka/netgear-sntp/
- 15-09, the Trojan Room coffee pot, 1991, told by its author Quentin Stafford-Fraser (read): cl.cam.ac.uk/coffee/qsf/coffee.html; the year on the Web (1993): Wikipedia.
- 15-08, all programs tried out; the rest from the man pages (mmap, shm_open, sem_init).
- 15-07, POSIX threads 1995, Alpine (musl) stack of 128 KiB, macOS without threads.h: general knowledge. "Success" after an error: tried out.
- 15-06, the self-pipe trick, D. J. Bernstein, about 1990 (read): cr.yp.to/docs/selfpipe.html. The rest: man pages and tried out.
- 15-05, McIlroy and "one feverish night" (read): en.wikipedia.org/wiki/Pipeline_(Unix), and Ritchie's paper as in 15-04 (year 1972 there, 1973 in Wikipedia, so "around 1972").
- 15-04, chdir and fork, 27 lines of assembly: Dennis Ritchie, "The Evolution of the Unix Time-sharing System" (read): nokia.com/bell-labs/about/dennis-m-ritchie/hist.html. Redis and fork: general knowledge.
- 15-03, the riddle, the story of the full disk and all facts: general knowledge and tried out. (No single source.)
- 15-02, the story of the visitor from MIT, Richard Gabriel, "The Rise of Worse is Better", about 1990 (read): dreamsongs.com/RiseOfWorseIsBetter.html. Netstrings, D. J. Bernstein, 1997: general knowledge. fread and EINTR: tried out with glibc and strace -e inject.
- 15-01, Ken Thompson and `creat`: general knowledge (Kernighan and Pike, The Unix Programming Environment, 1984).
- 14-99, Alaska Airlines flight 1282, January 2024, the overwritten voice recorder (read): en.wikipedia.org/wiki/Alaska_Airlines_Flight_1282
- 14-12, the seven bridges of Königsberg, Euler, 1736 (read): en.wikipedia.org/wiki/Seven_Bridges_of_K%C3%B6nigsberg. Dijkstra and the café in Amsterdam, 1956: general knowledge (his interview of 2001).
- 14-11, TimSort and the proof that failed, Stijn de Gouw, February 2015 (read, and search result): cwi.nl/en/news/java-bug-fixed-formal-methods-cwi, ir.cwi.nl/pub/23712. qsort of glibc, October 2023 and January 2024 (search result): inbox.sourceware.org/glibc-cvs
- 14-10, nine of ten binary searches wrong, and the overflow in Jon Bentley's own version (read): en.wikipedia.org/wiki/Binary_search (section Implementation issues)
- 14-09, the colours of the red-black tree, Guibas and Sedgewick, 1978 (read): en.wikipedia.org/wiki/Red%E2%80%93black_tree; AVL 1962: en.wikipedia.org/wiki/AVL_tree
- 14-08, binary search trees, Conway Berners-Lee and David Wheeler, 1960, labels on magnetic tape (read): en.wikipedia.org/wiki/Binary_search_tree
- 14-07, colliding keys as an attack, Alexander Klink and Julian Wälde, 28C3, December 2011 (search result): kb.cert.org/vuls/id/903934, bugzilla.redhat.com/show_bug.cgi?id=770929
- 14-06, LMAX, one thread and the ring buffer "Disruptor", 2011 (read): martinfowler.com/articles/lmax.html
- 14-05, the stack as a "cellar", Bauer and Samelson, 1955 to 1988, and Turing 1946 (read): en.wikipedia.org/wiki/Stack_(abstract_data_type). Shunting-yard, Dijkstra 1961, and Łukasiewicz: general knowledge.
- 14-04, linked lists and the change of the Linux kernel to C11, February 2022 (read): lwn.net/Articles/885941 (Jakob Koschel, Linus Torvalds, Arnd Bergmann). That version 5.18 made the change is general knowledge.
- 14-03, Joshua Bloch, "Does anyone actually use LinkedList?", April 2015 (search result; quoted in blog.jooq.org and javaspecialists.eu/archive/Issue334-ArrayList-vs-LinkedList-Puzzle.html)
- 14-02, folly, FBVector and the factor 1.5 (read): github.com/facebook/folly/blob/main/folly/docs/FBVector.md
- 14-01, O(n²) in a check of Windows (WMI), Bruce Dawson, 8 December 2019 (read): randomascii.wordpress.com/2019/12/08/on2-again-now-in-wmi
- 13-23, why long has 32 bits on Windows, Raymond Chen, 31 January 2005 (read): devblogs.microsoft.com/oldnewthing/20050131-00/?p=36563
- 13-99, ping of death, 21 October 1996 (read): insecure.org/sploits/ping-o-death.html, en.wikipedia.org/wiki/Ping_of_death
- 13-22, realloc with size 0 in different libraries, WG14 N2464, Robert Seacord, 2019 (read): open-std.org/jtc1/sc22/wg14/www/docs/n2464.pdf
- 13-22, zlib gives up the K&R style, Mark Adler, 14 April 2023, version 1.3 of 18 August 2023 (read): github.com/madler/zlib/commit/e9d5486e6635141f589e110fd789648aa08e9544, ChangeLog; first version 1 May 1995: en.wikipedia.org/wiki/Zlib
- 13-21, Stagefright and the repair that did not repair, April to 13 August 2015 (read): blog.exodusintel.com/2015/08/13/stagefright-mission-accomplished, theregister.com/2015/08/13/stagefright_patch_needs_repatch
- 13-20, #embed, JeanHeyd Meneide, "finally. #embed", 22 July 2022 (read): thephd.dev/finally-embed-in-c23
- 13-19, _ExtInt and _BitInt, Erich Keane (Intel), 21 April 2020 (read): blog.llvm.org/2020/04/the-new-clang-extint-feature-provides.html; renamed by WG14 (search result): lists.llvm.org/pipermail/cfe-commits/Week-of-Mon-20211206/395228.html
- 13-18, digit separators, Lawrence Crowl, 2007 to 2013 (read): open-std.org/jtc1/sc22/wg21/docs/papers/2007/n2281.html and 2013/n3499.html ("upper comma", Vandevoorde), isocpp.org/blog/2013/10/n3781 (adopted in Chicago). Versions of GCC and glibc in 13-18 to 13-22: gcc.gnu.org/gcc-9 to gcc-15/changes.html and NEWS of glibc 2.43 (read)
- 13-17, GCC becomes a C++ program, June 2008 to 2013 (read): gcc.gnu.org/legacy-ml/gcc/2008-06/msg00385.html, lwn.net/Articles/339262 (phase 1, 25 June 2009), gcc.gnu.org/gcc-4.8/changes.html. The reason (types that tidy up) is general knowledge.
- 13-16, inline assembly and the inlining decisions of GCC, Nadav Amit, October 2018 (read): gcc.gnu.org/pipermail/gcc/2018-October/227480.html (quote, 379 functions, macros as repair); gcc.gnu.org/onlinedocs/gcc/Size-of-an-asm.html (newlines and separators are counted, asm inline). That asm inline came with GCC 9: search result, lkml.iu.edu/1909.0/04764.html
- 13-15, Compiler Explorer, Matt Godbolt, 22 May 2012, renamed 30 April 2014 (only search result, pages refused): xania.org/202206/happy-birthday-ce, blog.jetbrains.com/clion/2017/10/godbolting-your-cpp-code
- 13-14, the declaration "Double-Checked Locking is Broken" (read, undated): cs.umd.edu/~pugh/java/memoryModel/DoubleCheckedLocking.html
- 13-13, compare and swap and the initials of Charlie Salisbury, about 1970: only from posts of Lynn Wheeler and the talk page (search result: groups.google.com/g/comp.arch/c/1zNPUHo8YoI, wikipedia Talk:Compare-and-swap); the box says that there is no document. en.wikipedia.org/wiki/Compare-and-swap (read).
- 13-12, Dijkstra's exam exercise and the philosophers, 1965 (read): en.wikipedia.org/wiki/Dining_philosophers_problem
- 13-11, the blackout of 14 August 2003 and the race in the alarm software XA/21 (read): theregister.com/2004/04/08/blackout_bug_report, en.wikipedia.org/wiki/Northeast_blackout_of_2003
- 13-10, the comment above PG_TRY in PostgreSQL (read): raw.githubusercontent.com/postgres/postgres/master/src/include/utils/elog.h. That Lua uses longjmp: lua.org/manual/5.4/manual.html, section 4.4.
- 13-09, regreSSHion, CVE-2024-6387, 1 July 2024 (read): qualys.com/regresshion-cve-2024-6387, en.wikipedia.org/wiki/RegreSSHion, openssh.org/txt/release-9.8
- 13-08, Rust, noalias and mistakes in LLVM and GCC, 2018 to 2021 (read): github.com/rust-lang/rust/issues/54878, github.com/rust-lang/rust/pull/82834
- 13-07, Volatiles Are Miscompiled, Eric Eide and John Regehr, EMSOFT 2008 (read): users.cs.utah.edu/~regehr/papers/emsoft08-preprint.pdf
- 13-06, Kaissa and bitboards, 1974 (read): en.wikipedia.org/wiki/Kaissa, en.wikipedia.org/wiki/Bitboard, chessprogramming.org/Bitboards
- 13-05, GCC 14 makes missing declarations an error (read): gcc.gnu.org/gcc-14/porting_to.html. The page of Debian about implicit pointer conversions is gone (404).
- 13-04, Python and PEP 3123, 27 April 2007 (read): peps.python.org/pep-3123
- 13-03, Excel 2007 and 77.1 times 850, September 2007 (read): joelonsoftware.com/2007/09/26/explaining-the-excel-bug (the number 12 is quoted there from Microsoft)
- 13-02, h264ref and GCC 4.8, April 2012 (read): gcc.gnu.org/gcc-4.8/changes.html; bug 53073 only through the search result (inbox.sourceware.org/gcc-bugs, gcc.gnu.org/ml/gcc-bugs/2012-04/msg01845.html)
- 13-01, Unix ported to the Interdata 7/32 and 8/32 by two independent groups, 1977 (read): usenix.org/conference/1998-usenix-annual-technical-conference/20th-anniversary-first-port-unix, en.wikipedia.org/wiki/Interdata_7/32_and_8/32
- 12-99, the planted mistakes for Linux, University of Minnesota, August 2020 to April 2021 (read): lwn.net/Articles/854645, lwn.net/Articles/853717. The page of the university (403) could not be read.
- 12-08, how Valgrind got its name (Heimdall), 2002 (read): valgrind.org/docs/manual/faq.html (question 1.2), en.wikipedia.org/wiki/Valgrind
- 12-07, lint, Stephen Johnson, 1978 (read): en.wikipedia.org/wiki/Lint_(software). Undecidability (Turing 1936, Rice 1953): general knowledge.
- 12-06, Barton Miller and the storm, autumn 1988 (read): pages.cs.wisc.edu/~bart/fuzz/Foreword1.html
- 12-05, CrowdStrike and the 21st field, 19 July 2024 (root cause analysis of 6 August 2024 read): crowdstrike.com/wp-content/uploads/2024/08/Channel-File-291-Incident-Root-Cause-Analysis-08.06.2024.pdf; number of computers and flights: en.wikipedia.org/wiki/2024_CrowdStrike-related_IT_outages
- 12-04, Twitter, passwords in an internal log, 3 May 2018 (read): krebsonsecurity.com/2018/05/twitter-to-all-users-change-your-password-now
- 12-03, Raymond Chen, impossible crashes and overclocking, 12 April 2005 (read): devblogs.microsoft.com/oldnewthing/20050412-47/?p=35923
- 12-02, Dave Baggett and the memory card of Crash Bandicoot, 1996 (read): gamedeveloper.com/programming/my-hardest-bug-ever
- 12-01, the case of the 500-mile e-mail, Trey Harris, about 1994 to 1997 (read, with its FAQ): ibiblio.org/harris/500milemail.html
- 11-99, reproducible builds, Debian, 2013 to 2017 (read): en.wikipedia.org/wiki/Reproducible_builds
- 11-11, BitKeeper and the beginning of Git, April 2005 (read): git-scm.com/book/en/v2/Getting-Started-A-Short-History-of-Git, linux.com/news/10-years-git-interview-git-creator-linus-torvalds
- 11-11, secret keys in public repositories, 2019 (read): ndss-symposium.org/ndss-paper/how-bad-can-it-git-characterizing-secret-leakage-in-public-github-repositories
- 11-10, tj-actions/changed-files and the moved tags, 14 March 2025 (read): stepsecurity.io/blog/harden-runner-detection-tj-actions-changed-files-action-is-compromised, cisa.gov (alert of 18 March 2025, CVE-2025-30066)
- 11-09, Knight Capital, 1 August 2012 (order of the SEC read): sec.gov/files/litigation/admin/2013/34-70694.pdf
- 11-08, KDE, autotools, SCons and CMake, 2005-06 (read): lwn.net/Articles/188693
- 11-07, CMake, Kitware and the National Library of Medicine, 1999 (read): aosabook.org/en/v1/cmake.html
- 11-07, Ninja and Chrome, Evan Martin, 2010 (read): aosabook.org/en/posa/ninja.html
- 11-06, Peter Miller, Recursive Make Considered Harmful, 1997 (reprint of 2006 read): accu.org/journals/overload/14/71/miller_2004
- 11-05, Stuart Feldman, Steve Johnson and make, about 1976 (read): tuhs.mirrorservice.org/Documentation/OralHistory/transcripts/feldman.htm; the tab: linuxtopia.org/online_books/programming_books/art_of_unix_programming/ch15s04.html
- 11-04, Raspbian, armel and armhf, 2012 (read; the pages give no date, the year is that of the first Raspberry Pi): raspbian.org/RaspbianAbout, raspbian.org/RaspbianFAQ
- 11-03, the program of 45 bytes, Brian Raiter (read): muppetlabs.com/~breadbox/software/tiny/teensy.html
- 11-02, gevent, -Ofast and the subnormal numbers, 6 September 2022 (read): moyix.blogspot.com/2022/09/someones-been-messing-with-my-subnormals.html; changed for -shared in GCC 13: gcc.gnu.org/gcc-13/changes.html (read)
- 11-01, Debian and the random numbers of OpenSSL, September 2006 to May 2008 (read): research.swtch.com/openssl, lists.debian.org/debian-security-announce/2008/msg00152.html, wiki.debian.org/SSLkeys
- 11-01, GCC 15 takes C23 by default, 2025: gcc.gnu.org/gcc-15/porting_to.html (read)
- 10-99, iPhone alarms, 1 to 3 January 2011: engadget.com/2010/12/31/iphone-alarms-may-fail-to-activate-on-new-years-day, macrumors.com/2011/01/03/iphone-alarm-bug-still-causing-issues-for-some-users
- 10-11, the printer driver and the floating-point exceptions, Raymond Chen, 3 July 2008: devblogs.microsoft.com/oldnewthing/20080703-00/?p=21753
- 10-10, WU-FTPD, SITE EXEC and format strings, 2000 (in the code since 1993, according to CERT): nvd.nist.gov/vuln/detail/CVE-2000-0573, diswww.mit.edu/menelaus/bt/15690, kb.cert.org/vuls/id/29823
- 10-09, PHP, Turkish and class names, bug 18556, July 2002 (read): bugs.php.net/bug.php?id=18556
- 10-08, Netgear routers and the semicolon, CVE-2016-6277, December 2016: kb.cert.org/vuls/id/582384, nvd.nist.gov/vuln/detail/CVE-2016-6277
- 10-07, AOLserver, one billion seconds, 12 May 2006 (read): dossy.org/2006/08/aolserver-y2038-and-bad-maxidlemaxopen-configuration-examples, jmason.ie/2006/07/20/171844a.html
- 10-07, Cloudflare and the leap second, 1 January 2017: blog.cloudflare.com/how-and-why-the-leap-second-affected-cloudflare-dns, theregister.com/2017/01/04/cloudflare_trips_over_leap_second
- 10-06, contradictory comparison functions and glibc's qsort, 30 January 2024, with Postfix's note of February 2002 (read): qualys.com/2024/01/30/qsort.txt
- 10-05, online poker, ASF Software, 1999: datamation.com/applications/how-to-cheat-at-online-poker-a-study-in-software-security, diswww.mit.edu/menelaus/bt/11717
- 10-05, A Million Random Digits, 1955: rand.org/pubs/monograph_reports/MR1418.html, en.wikipedia.org/wiki/A_Million_Random_Digits_with_100,000_Normal_Deviates
- 10-05, weak keys in network devices, 2012 (read): factorable.net
- 10-04, the Greens and 4.97 percent, Schleswig-Holstein, 5 April 1992 (read): mate.uprh.edu/~pnegron/notas4061/parliament.htm (Debora Weber-Wulff, 7 April 1992), en.wikipedia.org/wiki/1992_Schleswig-Holstein_state_election
- 10-03, PHP and 2.2250738585072011e-308, January 2011: bugs.php.net/bug.php?id=53632, nvd.nist.gov/vuln/detail/CVE-2010-4645, exploringbinary.com
- 10-03, size of strtod on a Cortex-M3 (newlib-nano, -Os): measured with arm-none-eabi-size on 2026-12-30
- 10-02, Sendmail, a char of 255 taken for -1, March 2003: nvd.nist.gov/vuln/detail/CVE-2003-0161, diswww.mit.edu/menelaus/bt/29554, lwn.net/Articles/27217
- 10-01, Lesk's portable I/O package, about 1973: Ritchie, csapp.cs.cmu.edu/2e/docs/chistory.html (read)
- 09-99, Nest thermostats, January 2016 (what was due to the update and what to the wiring is told in different ways): engadget.com/2016-01-14-nest-software-bug.html, techcrunch.com, news.sophos.com, fortune.com/2016/01/21/nest-issues
- 09-20, Shellshock, 24 September 2014 (found 12 September): en.wikipedia.org/wiki/Shellshock_(software_bug), openwall.com/lists/oss-security/2014/09/24/10
- 04-07 and 09-19, unsigned to signed in C23 is still implementation-defined: N3220, 6.3.1.3 (read; 04-07 corrected 2026-12-30)
- 09-19, Danny Cohen, On Holy Wars and a Plea for Peace, 1 April 1980 (read): rfc-editor.org/ien/ien137.txt
- 09-18, ext4 and the zero-length files, 2009: thunk.org/tytso/blog/2009/03/12/delayed-allocation-and-the-zero-length-file-problem, answers.launchpad.net/bugs/317781
- 09-16, Toy Story 2 nearly deleted, 1998 (accounts differ in details): thenextweb.com/news/how-pixars-toy-story-2-was-deleted-twice-once-by-technology-and-again-for-its-own-good
- 09-17, PostgreSQL and fsync, 2018: danluu.com/fsyncgate, wiki.postgresql.org/wiki/Fsync_Errors, lwn.net/Articles/752063
- 09-15, Not a typewriter (ENOTTY): en.wikipedia.org/wiki/Not_a_typewriter and its talk page (the stale errno)
- 09-14, left-pad, 22 March 2016: blog.npmjs.org/post/141577284765/kik-left-pad-and-npm, en.wikipedia.org/wiki/Npm_left-pad_incident
- 09-13, Parnas, On the Criteria To Be Used in Decomposing Systems into Modules, December 1972: cse.sc.edu/~mgv/csce330f24/ParnasCriteria.pdf
- 09-12, CONFIG_CPU_HOTPLUG in place of CONFIG_HOTPLUG_CPU: blog.linuxplumbersconf.org/2014/ocw/system/presentations/1863/original/rothberg.pdf, www4.cs.fau.de/Publications/2010/sincero_tartler_eurosys-life.pdf, lkml.org/lkml/2009/8/13/451 (the correction)
- 09-11, X macros from the 1960s: drdobbs.com/the-new-c-x-macros/184401387
- 09-10, Bournegol and the obfuscated C contest: research.swtch.com/shmacro, en.wikipedia.org/wiki/Bourne_shell, tuhs.org/pipermail/tuhs/2022-February/025450.html (who removed the macros is told in two ways, so the book gives no name)
- 09-09, the SQLite amalgamation: sqlite.org/amalgamation.html, sqlite.org/src (tool/mksqlite3c.tcl)
- 09-07, Google v. Oracle, 5 April 2021: en.wikipedia.org/wiki/Google_LLC_v._Oracle_America,_Inc., eff.org/deeplinks/2021/04/victory-fair-use-supreme-court-reverses-federal-circuit-oracle-v-google
- 09-08, Fast Kernel Headers, Ingo Molnar, 2 January 2022: lore.kernel.org/all/YdMkTjGSQFLEV5VB@gmail.com/t, lwn.net/Articles/880175
- 09-06, the inline disease, end of 2005: lwn.net/Articles/166172, lkml.org/lkml/2006/1/2/169
- 09-04, GCC 10 and -fno-common, 2020: gcc.gnu.org/gcc-10/porting_to.html, wiki.gentoo.org/wiki/Gcc_10_porting_notes/fno_common
- 09-05, the xz backdoor, 29 March 2024: openwall.com/lists/oss-security/2024/03/29/4, en.wikipedia.org/wiki/XZ_Utils_backdoor
- 09-03, Reflections on Trusting Trust, 1983-84: research.swtch.com/nih, win.tue.nl/~aeb/linux/hh/thompson/trust.html
- 09-02, GCC bug 8537, memset of a password removed, 2002: gcc.gnu.org/bugzilla/show_bug.cgi?id=8537, cwe.mitre.org/data/definitions/14.html
- 09-01, Backus and FORTRAN, 1954-57: softwarepreservation.org/projects/FORTRAN/paper/p165-backus.pdf, ibm.com/history/fortran
- 08-99, Brooks on flow charts and tables, The Mythical Man-Month, 1975: en.wikiquote.org/wiki/Fred_Brooks, web.eecs.umich.edu/~weimerw/2018-481/readings/mythical-man-month.pdf
- 08-10, Bonwick's slab allocator, 1994 (read in the paper): www.rcs.uwaterloo.ca/papers/slab.pdf, sections 2, 3 and 6.3
- 08-09, the kernel replaces zero-length and one-element arrays, 2020-23: github.com/KSPP/linux/issues/79, android-kvm.googlesource.com/linux/+/5224f79096170bf7b92cc8fe42a12f44b91e5f62
- 08-08, OpenSSL 1.1.0 makes its structures opaque, 2016: wiki.openssl.org/index.php/1.1_API_Changes, mta.openssl.org/pipermail/openssl-dev/2016-September/008530.html, issues.apache.org/jira/browse/HADOOP-14597
- 08-07, Betrayed by a bitfield (GCC, IA-64, btrfs), 2012: lwn.net/Articles/479575, lore.kernel.org/lkml/4F2C0D8A.70103@redhat.com/T
- 08-06, pahole and struct net_device (1664 to 1448 bytes), 2007: lkml.iu.edu/hypermail/linux/kernel/0704.0/0797.html
- 08-05, the fast inverse square root of Quake III: en.wikipedia.org/wiki/Fast_inverse_square_root, games.slashdot.org/story/06/12/01/184205
- 08-04, RFC 3514, the evil bit, 1 April 2003: rfc-editor.org/rfc/rfc3514, en.wikipedia.org/wiki/Evil_bit (removal the next day)
- 08-03, randstruct in the Linux kernel, 2016-17: lore.kernel.org/all/20161007154008.GB15400@twin.jikos.cz/T, openwall.com/lists/kernel-hardening/2017/05/26/22
- 08-02, structure assignment and K&R 1978: c-faq.com/struct/firstclass.html, tuhs.org/Usenet/comp.lang.c/1988-October/023213.html
- 08-01, Baggerly and Coombes, the gene lists shifted by one line, 2009: arxiv.org/abs/1010.1092, bioinformatics.mdanderson.org/Supplements/ReproRsch-Chemo
- 07-99, names in a Word file, February 2003: seclists.org/politech/2003/Jun/105, oreilly.com/library/view/internet-forensics/059610006X/ch08s02.html
- 07-08, Grace Hopper's nanoseconds: si.edu/es/object/nanoseconds-associated-grace-hopper:nmah_692464
- 07-07, MariaDB, misaligned stores and the vectorizer, 2013: gcc.gnu.org/bugzilla/show_bug.cgi?id=58039
- 07-06, Holzmann's ten rules, 2006: eecs.umich.edu/~imarkov/10rules.pdf; Doug Lea's malloc, 1987: gee.cs.oswego.edu/dl/html/malloc.html
- 07-04, London Ambulance Service, 4 November 1992: inquiry report, paragraph 4039, quoted in catless.ncl.ac.uk/risks/14/48
- 07-03, OpenSSH integer overflow, June 2002: nvd.nist.gov/vuln/detail/CVE-2002-0639, kb.cert.org/vuls/id/369347
- 07-02, Spirit rover, January 2004: en.wikipedia.org/wiki/Timeline_of_Spirit, cs.princeton.edu/courses/archive/spr08/cos333/mars.rover.pdf, spaceflightnow.com/mars/mera/040126spirit.html
- 07-05, Stack Clash, June 2017: qualys.com/2017/06/19/stack-clash/stack-clash.txt
- 16 or 18 (idea), Toyota, stack 94 percent used, Barr's testimony 2013 (one side's expert): homepage.divms.uiowa.edu/~tinelli/classes/181/Fall20/Papers/Barr13.pdf
- 07-01, Apollo core rope memory: righto.com/2019/07/software-woven-into-wire-core-rope-and.html, spectrum.ieee.org/software-as-hardware-apollos-rope-memory
- 06-99, Bentley, Knuth and McIlroy, 1986: cs61.seas.harvard.edu/site/pdf/p471-bentley.pdf, franklinchen.com/blog/2011/12/08/revisiting-knuth-and-mcilroys-word-count-programs
- 06-15, Notepad and "this app can break": en.wikipedia.org/wiki/Bush_hid_the_facts, devblogs.microsoft.com/oldnewthing/20070417-00/?p=27223
- 06-13, Mizuho and J-Com, 8 December 2005: cbsnews.com/news/stock-trade-typo-costs-firm-225m, nbcnews.com wbna10394551
- 06-12, genes and Excel, 2016 and 2020: theregister.com/2020/08/06/excel_gene_names, pubmed.ncbi.nlm.nih.gov/27552985; Annex K: open-std.org/jtc1/sc22/wg14/www/docs/n1967.htm and n2336.pdf
- 06-11, memcpy and the Flash sound, autumn 2010: bugzilla.redhat.com/show_bug.cgi?id=638477
- 06-10, GTA Online loading times, February 2021: nee.lv/2021/02/28/How-I-cut-GTA-Online-loading-times-by-70, mattkeeter.com/blog/2021-03-01-happen
- 06-09, Raymond Chen, the pointer cut to 32 bits, 2013: devblogs.microsoft.com/oldnewthing/20131226-00/?p=2263
- 06-08, SethBling and Super Mario World, 2015: en.wikipedia.org/wiki/SethBling, hackaday.com/2015/01/22/reprogramming-super-mario-world-from-inside-the-game
- 06-07, Ritchie on declarations: read in csapp.cs.cmu.edu/2e/docs/chistory.html (Critique); Stroustrup's "experiment that failed": quoted in dev.to/pauljlucas/musings-on-c-c-declarations-169o
- 06-06, PwnKit, January 2022: qualys.com/2022/01/25/cve-2021-4034/pwnkit.txt; Torvalds on good taste, TED 2016: github.com/mkirchner/linked-list-good-taste, linuxfoundation.org press release
- 06-05, Ritchie on noalias, March 1988: astro.princeton.edu/~rhl/dmr-on-noalias.html, tuhs.org/Usenet/comp.std.c/1989-October/001953.html
- 06-04, sizeof of an array parameter in the Linux kernel, September 2015: lkml.org/lkml/2015/9/3/428, lore.kernel.org/netdev/1441369488.1971.1.camel@sipsolutions.net/T
- 06-03, Cloudbleed, February 2017: en.wikipedia.org/wiki/Cloudbleed, theregister.com/2017/02/24/cloudbleed_buffer_overflow_bug_spaffs_personal_data
- 06-02, xchg and nop: checked with as and objdump on 2026-12-30
- 06-01, Tony Hoare, null reference 1965, talk 2009: infoq.com/presentations/Null-References-The-Billion-Dollar-Mistake-Tony-Hoare
- 05-99, David Warren and the black box, 1953-56: spectrum.ieee.org/the-inventor-of-the-black-box-was-told-to-drop-the-idea-and-get-on-with-blowing-up-fuel-tanks, nma.gov.au/defining-moments/resources/black-box-invented
- 05-06, Wii signing bug (strncmp), 2008: wiibrew.org/wiki/Signing_bug, marcan.st/uploads/25c3_console_hacking
- 06-14, UTF-8 on a placemat, September 1992: cl.cam.ac.uk/~mgk25/ucs/utf-8-history.txt
- 06-14, the "Effective Power" text that crashed iPhones, May 2015: snopes.com/iphone-effective-power-imessage-glitch
- 05-05, Morris worm, 2 November 1988: cs.swarthmore.edu/~newhall/readings/worm.pdf (Spafford), en.wikipedia.org/wiki/Morris_worm (the 10 percent is a guess)
- 05-04, Game of Life, October 1970, and the glider gun: ibiblio.org/lifepatterns/october1970.html, conwaylife.com/wiki/Conway's_Game_of_Life
- 05-03, Walter Bright, C's Biggest Mistake, 2009: digitalmars.com/articles/C-biggest-mistake.html
- 05-02, Heartbleed, April 2014: heartbleed.com, owasp.org/www-community/vulnerabilities/Heartbleed_Bug, en.wikipedia.org/wiki/Heartbleed
- 05-01, Deep Space 1 Remote Agent, May 1999: jpl.nasa.gov/news/remote-agent-experiment-meets-all-objectives, ai.jpl.nasa.gov rax-results-isairas99.pdf
- 04-99, Therac-25, 1985-87: Leveson and Turner 1993, classes.cs.uchicago.edu/archive/2022/spring/33100-1/papers/therac25.pdf
- 04-15, Mars Polar Lander, 1999: cs.washington.edu/homes/leveson/accidents/mpl_report_1.pdf and mpiat_summary.pdf
- 04-13, Vancouver index 1982-83: en.wikipedia.org/wiki/Vancouver_Stock_Exchange; Kahan and IEEE 754: drdobbs.com/architecture-and-design/184410314
- 04-14, Pentium FDIV bug, 1994: righto.com/2024/12/this-die-photo-of-pentium-shows.html
- 04-12, Voyager 2, one flipped bit, 2010: planetary.org/articles/2492, jpl.nasa.gov/news/engineers-diagnosing-voyager-2-data-system-update
- 04-11, the Indiana pi bill, 1897: mathworld.wolfram.com/IndianaPiBill.html, secure.in.gov/library/files/Pi_Bill.pdf
- 04-10, the precedence of &: Ritchie, csapp.cs.cmu.edu/2e/docs/chistory.html
- 04-09, Ariane 5 flight 501, 4 June 1996: inquiry board report, csapp.cs.cmu.edu/2e/docs/ariane5rep.html
- 04-08, the myth of Nuclear Gandhi: en.wikipedia.org/wiki/Nuclear_Gandhi, kotaku.com (civilization-creator-shoots-down-our-memories-of-a-nuke)
- 04-05, Tower of Hanoi, Lucas 1883: mathshistory.st-andrews.ac.uk/Extras/Hanoi, cs.wm.edu/~pkstoc/toh.html
- 04-04, Turing, Checking a large routine, June 1949: toccata.lri.fr/gallery/checking_a_large_routine.en.html, arxiv.org/pdf/1904.03917
- 04-02, prototypes from C++: Ritchie, The Development of the C Language, csapp.cs.cmu.edu/2e/docs/chistory.html
- 04-01, David Wheeler, EDSAC and subroutines: computerhistory.org/profile/david-john-wheeler, history.computer.org/pioneers/wheeler.html
- 04-03, Toyota, more than 11,000 global variables, 2013: users.ece.cmu.edu/~koopman/toyota (experts for the
  other side disagreed; say "an expert testified")
- 04-06, Gangnam Style counter, December 2014 (partly a joke by YouTube): techcrunch.com/2014/12/03,
  guinnessworldrecords.com/world-records/381953
- 04-07, Pac-Man level 256: techraptor.net/content/35-years-pac-man-kill-screen, tcrf.net/Bugs:Pac-Man_(Arcade); Boeing 787, 248 days, 2015: federalregister.gov/documents/2015/05/01/2015-10066
- 03-07, largest known prime, October 2024: mersenne.org/primes/press/M136279841.html
- 03-08, Bloch 2006: research.google/blog/extra-extra-read-all-about-it-nearly-all-binary-searches-and-mergesorts-are-broken;
  Rhind papyrus: britishmuseum.org EA10057; Dijkstra 1968 and its title by Wirth: cs.utexas.edu/~EWD (EWD215), en.wikipedia.org/wiki/Considered_harmful
- 03-06, Roman leap years: penelope.uchicago.edu/encyclopaedia_Romana/calendar/romancalendar.html
- 03-02, Excel and 1900: learn.microsoft.com/office/troubleshoot/excel/wrongly-assumes-1900-is-leap-year
- 03-03, number plate NULL, 2019: ioactive.com (how-a-null-license-plate-landed-one-hacker-in-ticket-hell),
  schneier.com/blog/archives/2019/08/license_plate_n.html
- 03-04, AT&T, 15 January 1990: users.csc.calpoly.edu/~jdalbey/SWE/Papers/att_collapse
- 03-05, Zune, 31 December 2008: learn.microsoft.com/archive/blogs/asklar/hello-w0rld0
- 02-99, Gimli Glider, July 1983: faa.gov/lessonslearned/transportairplane/accidents/CGAUN, en.wikipedia.org/wiki/Gimli_Glider
- 02-05, Patriot battery, Dhahran 1991: gao.gov/assets/imtec-92-26.pdf;
  why the errors did not cancel: Skeel, SIAM News 1992, www-users.cse.umn.edu/~arnold/disasters/Patriot-dharan-skeel-siam.pdf
- 02-06, DEL and paper tape: en.wikipedia.org/wiki/Delete_character, history.computer.org/pioneers/bemer.html
- 02-07, Linux backdoor attempt 2003 (`=` for `==`): blog.citp.princeton.edu/2013/10/09/the-linux-backdoor-attempt-of-2003
- 02-08, Linux tun check removed by GCC, 2009: nvd.nist.gov/vuln/detail/CVE-2009-1897
- 02-01, Ada Lovelace's Note G: ams.org/journals/notices/202403/noti2890, en.wikipedia.org/wiki/Note_G
- 02-02, Apple "goto fail", February 2014: imperialviolet.org/2014/02/22/applebug.html, queue.acm.org/detail.cfm?id=2620662
- 02-03, iPhone Wi-Fi name "%p%s%s%s%s%n", 2021: malwarebytes.com/blog (how-one-word-can-disable-an-iphones-wifi)
- 02-04, USS Yorktown, September 1997: route-fifty.com/digital-government/1998/07 (smart-ship-dead-in-the-water)
- 01-03, first Unix manual, 3 November 1971: nokia.com/bell-labs/about/dennis-m-ritchie/1stEdman.html (that printing terminals led to
  the short names is only "probably": no source found)
- 01-04, Apollo 11 alarm 1202: nasa.gov Apollo Lunar Surface Journal, a11.1201-pa.html;
  discovermagazine.com/the-sciences/apollo-11s-1202-alarm-explained
- 01-05, moth in the Harvard Mark II, 1947: si.edu/object/log-book-computer-bug:nmah_334663
- 01-06, Leibniz: historyofinformation.com id=454; bit and byte: wordorigins.org/big-list-entries/bit-byte,
  historyofinformation.com id=4305
- 01-07, Mars Climate Orbiter, 1999: llis.nasa.gov MCO report, jpl.nasa.gov news
- 01-08, Unix V4 tape found in 2025: price.utah.edu/2025/11/10, theregister.com/2025/12/23/unix_v4_tape_successfully_recovered;
  Ritchie, The Development of the C Language: nokia.com/bell-labs/about/dennis-m-ritchie/chist.html
- 01-02, XcodeGhost, September 2015: unit42.paloaltonetworks.com (malware-xcodeghost-infects-39-ios-apps),
  malwarebytes.com/blog/news/2015/09/xcodeghost-malware-infiltrates-app-store
- 01-03, Steam for Linux bug, January 2015: pcworld.com/article/2871653,
  theregister.com/2015/01/17/scary_code_of_the_week_steam_cleans_linux_pcs, gamingonlinux.com

## Untested items
- 21-01: the device ran only in QEMU. That TMP102 and LM75 can take the place of the TMP105 is from general knowledge of their registers.
- 20-99: checks.yml for GitHub Actions: no access to such a server. check.sh was run.
- 20-06: perf record and perf report: perf is not available under WSL here.
- 20-05: the workflow file for GitHub Actions: written from general knowledge of its documentation, no access to such a server. All scripts that it calls were run.
- 20-02: the two doxygen commands: Doxygen is not installed. The comments themselves were checked with -Wdocumentation of clang-tidy.
- 19-99: thermostat 14 ran only in QEMU. The time of the I2C bus (0.9 ms) is calculated, not measured.
- 19-13: commercial checkers are only named. The rules are described in our own words, because their text is protected.
- 19-12: OpenOCD, real probes, logic analysers, RTT, SWO, ETM and MTB are only described (no board). Attaching, watchpoints and packets were tried with the GDB server in QEMU.
- 19-11: no signature was checked on the chip; secure boot, fuses and libraries for chips are only described. SHA-256 was compared with sha256sum for 0, 13, 55, 56 and 1000 bytes.
- 19-10: the receiver of an update is only described; the emulator puts the image into the free place. Flash is played by plain memory.
- 19-09: locking of sectors, tidying up peripherals and the restart before the jump are only described.
- 19-08: the wall with the MPU between tasks, `PSPLIM` and `uxTaskGetSystemState` are only described.
- 19-07: stream buffers from a handler and `xTimerPendFunctionCallFromISR` are only described.
- 19-06: recursive mutex and priority ceiling are only described.
- 19-05: the cost of a queue call in cycles is an estimate. Stream buffers and queue sets are only described.
- 19-04: the 0.02 ms for a tick are an assumption. EDF in Zephyr and Linux is only described.
- 19-03: Zephyr and `xTaskCreateStatic` are only shown, not run. The makers' tools (STM32CubeIDE, ESP-IDF) are only described.
- 19-02: the cost of a context switch in cycles is an estimate (QEMU counts none).
- 19-01: the numbers of the saw are invented. Costs of tasks (RAM, microseconds) are typical values, not measured. PREEMPT_RT is only described.
- 18-99: thermostat 13 has no real burner and no real flame sensor: the chip version plays the flame. Watchdog, crash note and safe mode ran in QEMU.
- 18-14: nothing about RISC-V was run: there is no compiler for it here. Subregions and cache attributes of the MPU are only described.
- 18-13: IMPRECISERR and lockup are only described, because QEMU always reports bus errors exactly.
- 18-12: brown-out and sleep modes are only described and calculated. The watchdog with its warning and reset was tried in QEMU.
- 18-10: the factor between float and fixed point was measured in QEMU, which counts instructions and not cycles.
- 18-05: the costs of 10, 60 and 300 cycles are typical values, not measured (QEMU counts no cycles).
- 18-04: the board has no data cache, so the cache is simulated on the PC. That a Cortex-M7 reorders accesses is only described.
- 18-02: the latency was measured in QEMU, which does not count real cycles, so only the influence of the lock was shown.
- 18-01: saved cycles by tail-chaining and late arrival, and chips with fewer than 8 bits of priority, cannot be shown in QEMU.
- 17-99: thermostat 12 ran only in QEMU. The buttons cannot be pressed there, so they were tested on the PC only.
- 17-15: I2S, SDIO, USB, Ethernet on a chip, BLE and PCIe are only described. Only their data formats were tried on the PC.
- 17-14: the store was tried only with a simulated flash on the PC.
- 17-13: our board has no DMA in QEMU, so it is simulated on the PC.
- 17-12: CAN is only simulated on the PC, our board has none.
- 17-11: clock stretching and the blocked bus were tried only with a simulated slave on the PC.
- 17-10: our board in QEMU has no SPI slave, so only loopback was tried. The flash chip is simulated on the PC.
- 17-09: RS-485 is only described and simulated.
- 17-08: an overrun cannot be shown in QEMU, because it waits until the last byte has been fetched.
- 17-07: ADC and DAC are simulated on the PC, our board has none in QEMU.
- 17-06: the RTC is simulated on the PC, our board has none in QEMU.
- 17-05: PWM outputs are not in QEMU for our board, so the driver was tested against simulated registers only.
- 17-04: input capture and encoder mode are not in QEMU for our board, so everything is simulated on the PC.
- 16-99: thermostat 11 ran only in QEMU, never on a real board. Characters that arrive faster than one per millisecond would be lost there; the chapter says so.
- 16-13: the race before `wfi`, tail-chaining and jitter are only described.
- 16-12: the commands for OpenOCD and st-flash were not run (no board). GDB's `load` was tried with QEMU.
- 16-11: `_reent`, `__malloc_lock`, RTT and SWO are only described. In the newlib of Ubuntu, `%zu` prints `zu`, also in the large library (tried).
- 16-10: `UNALIGN_TRP` has no effect in QEMU 10.2.1 (tried), so only described. Erasing the flash is imitated by plain writing, which QEMU allows. Caches, the memory protection unit and `retain` are only described.
- 16-09: that starting values are missing after switching off without `AT > flash` cannot be shown in QEMU, only described.
- 16-08: bootloader, boot pins and VTOR are only described here (Part 19 builds one).
- 16-06: no real circuit was built. The programs simulate the pins.
- 16-05: the excerpt from a vendor header was not compiled (the header is not installed).
- 16-02: the STM32F103 is only described, never run. In QEMU, the program memory can be written to, unlike on a real chip (tried).
- 16-01: no real board was available. Everything marked "chip" ran only in QEMU.
- 15-14: the driver cups.c was never loaded into a real kernel (needs sudo and kernel sources, which are missing in WSL). It was compiled unchanged against box.h, a stand-in, and tested there. Also not tested: Makefile, insmod, the device tree example (dtc is not installed), the snippets with wait queues.
- 15-13: the two sentences about I2C and SPI in the in-firmware box (no such device was connected).
- 15-12: no real serial device was connected. `serial_open` was only compiled; `usbipd-win`, `picocom`, `dialout` and the USB latency timer come from documentation and general knowledge.
- 13-23: the sizes on Windows are described, not run. Those of the Cortex-M were asked from arm-none-eabi-gcc (-dM -E).
- Browser check of Part 19, 2026-12-31 (built-in browser): links of all 14 pages, phone width (375) and desktop width, dark mode, all drawings.
- Browser check of Part 13, 2026-12-31 (built-in browser): links of all 23 pages, phone width (375) and desktop width, dark and light mode, diagrams and quizzes.
- 13-21: AddressSanitizer of GCC 15 does not know %w32d, so one program runs without sanitizers. A wrong size for free_sized is not noticed by glibc 2.43 or ASan (tried).
- 13-18 to 13-22: the older versions of GCC and glibc in the tables come from their lists of changes. Only GCC 15.2 and glibc 2.43 were run.
- Book content: 01-01 names a website (onlinegdb.com). Its Language list and Run button were
  seen on 2026-12-30, but no program was run there.
- Kit: only Edge was tried with pages opened from disk; Firefox, Safari and a screen reader
  were not. QEMU: since 2026-12-31, bare-metal programs run on mps2-an385; `-trace "led_change*"` shows the LEDs.

- Browser check of Part 11, 2026-12-31: links, a quiz, all kinds of its diagrams, dark mode and phone width were fine.
- Browser checks of Parts 1 to 10, 2026-12-30: links, quiz button, reorder, bit playground, light and dark
  mode and phone width were fine in the built-in browser.
- 13-16: the Cortex-M functions are compiled, not run. godbolt.org is described as the way for Arm computers, not tried. The examples for x86-64 do not work on Arm (uname -m: aarch64).
- 13-11: ThreadSanitizer of GCC 15 crashes with `thrd_create`, so 13-11 and 13-12 have a header `tsan-threads.h` that maps <threads.h> to pthreads.
- 12-06: libFuzzer (needs Clang) and AFL++ are described, not run.
- 12-02: attaching GDB to a running program (`gdb -p`) is NOT TESTED: Ubuntu allows it only with sudo.
- 10-09: `localedef` needs the package `locales`. The book checks its own locales in de, en_IN and tr.
- 06-14: line endings and encodings on Windows and the MSVC option /utf-8 are described, not run.
- 01-08: Clang and MSVC are described, not run (not installed).
- 01-02: seven command blocks are NOT TESTED (WSL install, Multipass on a Mac, apt install, Docker,
  and commands that need the reader's own folder). Compared with the official Microsoft, VS Code
  and Multipass pages on 2026-12-30, except the Docker, Xcode and MSYS2 commands and the
  details of the VS Code menus and Explorer, which were written from general knowledge.
  The chapter now says so for Docker (corrected 2026-12-30). The apt install was simulated with
  `apt-get -s` on Ubuntu 26.04: all four packages exist.
- 01-03: one command block is NOT TESTED (it needs the reader's own folder). Tab, Ctrl+C and
  `man` are described, not run. The Steam story was checked against press reports from January 2015.

## Routes for index.html
- First read: Parts 1-9, then 11-01, 11-02, 11-05, 11-07, 11-11, Part 12. [Core] only.
- Firmware: first read, then 11-03, 11-04, 11-10, 13-01 to 13-07, 13-23, 14-01, 14-05, 14-06,
  Parts 16-20 and the final project.
- Everything: all parts in order.

## Analogies (one per concept, for the whole book)
| Concept | Analogy | Where it breaks down | First used |
|---|---|---|---|
| program | a recipe | a cook uses common sense, a computer does what you wrote | 01-01 |
| terminal | a chat with your computer | a friend guesses what you mean, a terminal does not; it may not ask "are you sure?" | 01-02 |
| working directory | standing in a room of a building; `cd` walks through a door | `cd` can jump straight to any folder | 01-03 |
| program, process and computer | recipe, cooking, kitchen: storage = shelf, memory = worktop, processor = cook | the cook understands the dish | 01-04 |
| variable | a locker with a name on the door; one value inside; never empty | reading only copies the value | 02-01 |
| comment | a pencil note in the margin of a cookbook | a note stays true, code changes | 02-02 |
| format string | a printed form with blank fields | printf does not notice a wrong value | 02-03 |
| remainder | the hands of a clock | a clock shows 12 for 0; negative numbers | 02-04 |
| double | a ruler with fine marks; a value lies on a mark | the marks get further apart for large numbers | 02-05 |
| characters | a drawer of numbered stamps | there are more than 128 characters | 02-06 |
| `=` and `==` | an order and a question | both have a value, so the compiler may not notice | 02-07 |
| undefined behaviour | the guarantee on a drill used as a hammer | in C you often do not notice | 02-08 |
| `if` and `else` | a railway switch | a condition is worked out again each time | 03-01 |
| `&&` and `\|\|` | two doors in a row, two doors side by side | an expression can do something, a door cannot | 03-02 |
| `scanf` and `&` | tell somebody the number of the locker, not what is in it | a wrong number is not noticed | 03-03 |
| waiting input | a queue in front of a ticket office | - | 03-03 |
| `switch` | a lift with labelled floors; `break` is the exit door | the program does not notice the next floor | 03-04 |
| `while` | walking round the block with a coin for each round | a program does not get tired | 03-05 |
| `for` and its limits | numbered seats in a row | in a loop you must think about both ends | 03-06 |
| nested loops | hour hand and minute hand | the outer counter stands still | 03-07 |
| loop invariant | pouring water between two buckets | a wrong body can lose a value | 03-08 |
| command loop | a conductor and the orchestra | one thing at a time | 03-99 |
| function | a specialist behind a counter: you hand something in and get something back | a function has no patience and no judgement | 04-01 |
| scope and lifetime | offices with name plates | nobody cleans the office for the next one | 04-03 |
| top-down design | a kitchen with several cooks | - | 04-04 |
| recursion | asking down the line in a queue | the queue (stack) has an end | 04-05 |
| integer types | boxes S, M, L, XL | a box that is too small does not refuse | 04-06 |
| two's complement | a clock with 256 marks | - | 04-07 |
| conversions | a table for two people with different languages | - | 04-08 |
| range check | a guard at the gate | - | 04-09 |
| order of evaluation | a recipe with three bowls | - | 04-10 |
| lvalue | a locker and a slip of paper | - | 04-11 |
| mask | a stencil and a spray can | - | 04-12 |
| floating point | the ruler of 02-05, whose marks get further apart | - | 04-13 |
| NaN | a note that says "unknown" | a program does not stop to ask | 04-14 |
| static variable | a notebook in a locked drawer | there is only one notebook | 04-15 |
| decisions and input/output | the kitchen and the waiter | a kitchen remembers its fridge | 04-99 |
| debugger | a film and the pause button | it cannot go back; a program that measures time notices | 05-01 |
| array | houses in a street, built wall to wall | nothing marks the end of the street | 05-02 |
| array in a function | the address of the first house for a painter | the painter does not see where your street ends | 05-03 |
| grid | a page of text: one long ribbon, cut into lines | the end of a row is a border for C | 05-04 |
| string | a goods train with a red lamp on the last wagon | behind the last wagon, memory goes on | 05-05 |
| copying with a limit | writing on a label for a jar | a program does not see that the name was cut off | 05-06 |
| ring buffer | a round table with twelve plates | an array does not show which one is fresh | 05-99 |
| pointer arithmetic | a person walking from house to house | a pointer can walk on into the fields | 06-03 |
| array and pointer | houses, and a visiting card with an address | in speech, both are mixed up | 06-04 |
| const | a museum visitor, and a restorer at one picture | others may still change the picture | 06-05 |
| pointer to a pointer | a locker with a slip in it | nobody does it for a single thing | 06-06 |
| declaration | a parcel, unpacked from the inside | real parcels are opened from the outside | 06-07 |
| function pointer | a telephone number of a craftsman | a wrong address is carried out as if it were instructions | 06-08 |
| void pointer | the cloakroom: a number, and nobody knows what is in the bag | bytes do not say what they mean | 06-09 |
| string functions | workers without a foreman | they never come back to complain | 06-10 |
| memmove | moving books on a shelf, beginning at the free end | memory keeps the old content | 06-11 |
| snprintf | a strip of paper of a certain length | nobody notices a text that was cut off | 06-12 |
| fgets | a secretary who takes the whole letter | the desk has a certain size | 06-13 |
| UTF-8 | trains with a label on the engine | a text can be cut between engine and wagon | 06-14 |
| wchar_t | boxes of equal size | on Windows, the boxes are too small | 06-15 |
| table of words | a box of index cards | a program looks through all cards | 06-99 |
| areas of memory | a workshop: book, wall, fixed tools, workbench, store room | nobody clears the shelves for you | 07-01 |
| malloc and free | a store room with numbered shelves | the heap believes everything you say | 07-02 |
| realloc | moving to a larger flat | nobody gives up the old flat first | 07-03 |
| ownership | a library book, borrowed or given away | copies of a pointer all look the same | 07-04 |
| stack frames | open books with bookmarks | a closed book keeps its content | 07-05 |
| heap blocks | a parking lane with signs | drivers do not park on somebody's sign | 07-06 |
| alignment | eggs in boxes of six | a person takes eggs from anywhere | 07-07 |
| cache | kitchen cupboard and supermarket | the hardware decides what is in the cupboard | 07-08 |
| hex dump | a contact sheet of photographs | one must know what to expect | 07-99 |
| structure | a printed index card, filled in | no notes in the margin | 08-01 |
| structure as parameter | a card, a photocopy or a note where the card lies | a copied note leads to the same drawer | 08-02 |
| start values | a form with labels | even a nameless slip lies somewhere and disappears | 08-03 |
| enum and flags | rotary switch of an oven, row of light switches | `=` presses all others up | 08-04 |
| union | a box with a label | a wrong label is not noticed | 08-05 |
| padding | suitcases on a shelf with marks | the compiler never moves them closer | 08-06 |
| bit-fields | a pill box | the order of the compartments is not written on it | 08-07 |
| opaque type | a cloakroom with numbers | only protects against honest people | 08-08 |
| flexible member | a car with a trailer | the trailer cannot be uncoupled | 08-09 |
| memory pool | a stack of trays in a canteen | the old soup is still on the tray | 08-10 |
| compiler stages | somebody translating assembly instructions | a person asks back, a compiler does not | 09-01 |
| as-if rule | menu and kitchen | contradictory orders are not questioned | 09-02 |
| build | a magazine: authors and layout | the linker compares only names | 09-03 |
| symbols | a notice board with offers and searches | nobody notices lamp and camp | 09-04 |
| start of a program | a theatre evening | the loader takes whatever has the right name | 09-05 |
| inlining | a recipe inside a recipe | one correction reaches every copy | 09-06 |
| header file | shop window and workshop | the window is copied into each file | 09-07 |
| forward declaration | names in an address list | the compiler reads only once | 09-08 |
| linkage | first names and car numbers | two files with static never meet | 09-09 |
| macros | find and replace in an editor | the source text stays as it was | 09-10 |
| X-macro | a guest list and stencils | hard to read at first sight | 09-11 |
| conditional compilation | a dressmaker's pattern | the compiler sees only one of the lines | 09-12 |
| modules | kitchen appliances | the border can still be moved | 09-13 |
| libraries | a tool box, a workshop round the corner | each program takes copies | 09-14 |
| errno | a note on the fridge | each thread has its own | 09-15 |
| file position | a book and a finger | two people can have a finger in it | 09-16 |
| buffer | a letter basket by the door | the post office has a basket, too | 09-17 |
| binary records | cassette and numbered cinema seats | nothing can be inserted in the middle | 09-18 |
| file format | a letter abroad that leaves nothing open | a file cannot be asked | 09-19 |
| arguments | a secretary who puts slips of paper on the desk | a secretary would notice a strange slip | 09-20 |
| the library | a public library: headers are catalogue cards, the machine code is in the store room | your computer normally has only the machine code | 10-01 |
| ctype | a row of 256 numbered hooks with cards | there is one more hook for -1, `EOF` | 10-02 |
| `strtol` and `atoi` | a coin counting machine that stops at a button | with digits, the order matters | 10-03 |
| radians | a string laid along the rim of a round table | nobody can lay 6.28 strings exactly | 10-04 |
| `rand` and its seed | a thick book full of digits; the seed is the page | it is calculated; who knows the book finds the page | 10-05 |
| `qsort` | an assistant who cannot read holds up two boxes and asks | a human would notice contradictory answers | 10-06 |
| `time_t` and `struct tm` | numbered stones along a road, and addresses | the same stone has different addresses for different people | 10-07 |
| ways to end a program | leaving a holiday home with a list on the door | the operating system tidies up after a program | 10-08 |
| locale | table manners of the guest's country, but not in the kitchen | `setlocale` changes the whole program | 10-09 |
| variadic arguments | a conveyor belt with parcels in brown paper | no way to look into a parcel first, and no way back | 10-10 |
| complex numbers | a pin on a round map on a turntable | multiplying also stretches the map | 10-11 |
| fixing the first error | following directions through a town; after one wrong turn all later steps look wrong | GCC tries to find its way back | 01-05 |
| binary | light switches with 8, 4, 2, 1 painted above | memory loses its bits without power; bits do not say what they mean | 01-06 |
| planning | a drawing before the house | code is easier to change than a house | 01-07, 01-99 |
| C standard | the rules of chess; compilers are chess sets | the standard leaves some things open | 01-08 |
| swapping with temp | drinks in two cups need an empty third cup | - | 06-02 (pilot) |
| pointer | a slip of paper with a locker number; the variable is the locker | a pointer is itself in a locker | 06-01, 06-02 (pilot) |
| pass by value | a photocopy of what is in the locker | - | 04-02, 06-02 (pilot) |
| warnings | a proof-reader with a tick list | GCC never asks whether you really wanted to say this | 11-01 |
| options of GCC | ordering a bicycle with a form | a wrong drawing can seem to work with one tick and fail with another | 11-02 |
| `--gc-sections` | moving boxes that the movers do not open | things do not ask for each other, functions do | 11-03 |
| security options | a net under a tightrope | the net catches only some falls | 11-04 |
| make | a cook who compares the times on the labels | the cook knows what belongs in a soup, make does not | 11-05 |
| lists of headers | somebody who writes down each ingredient as it is taken from the shelf | the list exists only after the first cooking | 11-06 |
| CMake | an architect who draws plans for the local building firm | an architect asks if a wish makes no sense | 11-07 |
| PRIVATE, INTERFACE, PUBLIC | notes in a restaurant: for the kitchen, for the guests, for both | a detail that is handed on by mistake is soon used by somebody | 11-08 |
| presets | the buttons of a sewing machine | the machine forgets a changed wheel, the cache does not | 11-09 |
| installing | from the workshop to the shelf in the shop, with a label | everybody gets a copy, and nobody clears the shelf | 11-10 |
| staging area and commit | packing a parcel, with a label | the things also stay on your table | 11-11 |
| debugging | a doctor who asks, guesses and tests before treating | a program can be tried a hundred times, a patient cannot | 12-01 |
| debugger, second time | a stage with frozen actors, and a guard beside the vase | the rest of the world does not stand still | 12-02 |
| core dump | the black box of an aeroplane | it holds one single moment, not the last hours | 12-03 |
| assertion | a fuse in the cellar: the damage stays small and early | nobody wants a fuse that switches off a pacemaker | 12-04 |
| tests | a net whose threads hang where something usually falls | the net knows only what you believe is right | 12-05 |
| coverage | a town map with white areas | a line only says that somebody walked there, not that they looked | 12-06 |
| static analysis | the proof-readers of a publishing house | the tools do not know what the program is for | 12-07 |
| dynamic analysis | three guards in a museum: borders, house rules, a record of every touch | they do not see what is not on their list | 12-08 |
| hunting mistakes | developers who read 190 old changes again | - | 12-99 |
| portability | a recipe that travels: eggs, cups, order, minus five minutes | a compiler does not ask back | 13-01 |
| the optimiser | a detective who believes every word of the witness | a compiler does not ask back | 13-02 |
| object representation | a letter: text, margins and a coffee stain | nobody who works with the value sees the stain | 13-03 |
| strict aliasing | drawers with labels, and a fast assistant who relies on them; the caretaker `unsigned char` opens all | memory has no labels, only the compiler does | 13-04 |
| compatible types | two halves of a contract, signed in two rooms | object files never talk about types | 13-05 |
| all bits at once | a row of light switches and a stencil | the processor cannot see which light is on | 13-06 |
| volatile | a telephone call, and a note on your own desk | you get no answer from a register | 13-07 |
| restrict | two cooks in one kitchen, each with their own bowl | compiled code never notices the common bowl | 13-08 |
| signal | a tap on the shoulder while you are writing a sentence | a program cannot say "one moment, please" | 13-09 |
| setjmp | a bookmark in a book | a reader notices if the page has been torn out | 13-10 |
| threads | two people in one kitchen, each with their own board | threads see nothing of each other | 13-11 |
| condition variable | the waiting room of a doctor | a call that nobody hears is gone | 13-12 |
| atomic | the ticket machine at an office | it protects only its one number | 13-13 |
| memory ordering | letters between two towns; a registered parcel is a release | letters get lost, writes only arrive late | 13-14 |
| assembly | a cook with a few bowls and a storeroom far away | the instructions contain no purpose | 13-15 |
| inline assembly | a secretary who copies a sentence in a foreign language, with a form: comes out, is needed, is disturbed | the compiler never asks back | 13-16 |
| name mangling | two offices and one letterbox: first name, or full name with the parameters | a postman might ask, a linker never does | 13-17 |
| new keyword | a word moves from the garden shed into the house | it takes a name away from everybody | 13-18 |
| _BitInt | clothes made to measure, and S to XL from the shop | a _BitInt(12) saves nothing in memory | 13-19 |
| attributes | stickers on a parcel | a compiler believes the sticker "need not be checked" | 13-20 |
| new library functions | the toolbox that everybody gets | not everybody has the new box yet | 13-21 |
| same structure twice | two forms with the same text, without a serial number | a person overlooks small differences, the compiler does not | 13-22 |
| decoder | a customs officer: outside first, then compare with the list, then look for anything left over | the officer can ask the sender | 13-99 |
| declaration | the label on a jar: what is in it, how to handle it, who may open the cupboard | a pointer is a jar with the place of another jar | 13-23 |
| Big-O | invitations to a party: radio, telephone, everybody shakes hands | handshakes can happen at the same time | 14-01 |
| growing array | moving house with boxes | an array tells nobody its new address | 14-02 |
| linked list | a treasure hunt with notes; `arrow` is the line on the paper | a note in the bin can still be read | 14-03 |
| ring with sentinel | a round dance; the child with the red cap | a child notices if the neighbour goes home | 14-04 |
| stack and queue | a pile of plates, and the queue at a till | with real plates, one can look at the lowest one | 14-05 |
| ring as a queue | the round table of 05-99, now with a cook and a guest | an empty plate can be seen, an empty place in an array cannot | 14-06 |
| hash table | a cloakroom with calculated hooks | in a cloakroom, one can look for a red coat | 14-07 |
| search tree | signposts in the woods | one cannot walk across from hut to hut | 14-08 |
| rotation | a mobile that is hung up at another point | a mobile goes by weight, the tree by height | 14-09 |
| binary search | two fences around a field with a sheep | the sheep can run away | 14-10 |
| sorting | cards in the hand, piles of exam papers | with paper, pushing in is free | 14-11 |
| graph search | chalk marks in a labyrinth | nobody really walks, the program jumps between junctions | 14-12 |
| event ring of the thermostat | messages for somebody who has time later | the ring refuses new messages if it is full | 14-99 |
| system call | the counter in the archive | nobody comes, it is the same processor | 15-01 |
| reading from a pipe | the letter box | letters have borders, bytes have none | 15-02 |
| file, inode and name | coat and tickets in a theatre | an open file stays without any ticket | 15-03 |
| fork | the photocopied notebook | open files are shared, pages are only copied when written | 15-04 |
| pipe | the speaking tube on a ship | a pipe stores, and each byte is heard only once | 15-05 |
| pending signal | the flag on the letter box | a signal has no content | 15-06 |
| threads.h and pthreads | two keyboards for the same instrument | on some systems, only one is there | 15-07 |
| mmap | a window in the wall | if the page behind it is missing, the program crashes | 15-08 |
| socket, bind, listen, accept | the telephone at the reception | TCP does not notice that the other one is gone | 15-09 |
| UDP | postcards in place of a phone call | datagrams need milliseconds, and hardly any is lost during testing | 15-10 |
| poll | the night porter with the board of lamps | a long conversation in one room stops everything | 15-11 |
| regular work | the bus at 8:00 and the walk 24 hours after coming back | if the work is too long, the bus has left | 15-12 |
| plugin interface | the power socket | a wrong plugin fits perfectly and destroys something afterwards | 15-13 |
| copy_from_user | the customs officer and the table | an officer sees suspicious people, a driver does not | 15-14 |
| event loop of the service | visitors are guests, the room must stay warm | (a rule, not an analogy) | 15-99 |
| register | a letter box without a bottom, with a cable behind it | reading can give something different from what was written | 16-01 |
| chip, bus, peripherals | a small town with house numbers | in a town, the workshops open by themselves | 16-02 |
| field and mask | a stencil over a board with 32 switches | the processor always writes all 32 at once | 16-03 |
| read-modify-write | two people, one whiteboard and a photo | people would notice each other | 16-04 |
| register structure | the furniture plan of a hotel room | nobody in the room tells you that the plan is wrong | 16-05 |
| voltage, current, resistor | water in pipes | an open wire does not leak, its voltage is undefined | 16-06 |
| ELF file | a removal van with labelled boxes | the box .bss is empty | 16-07 |
| vector table | the emergency plan at the door | the core goes to every address that is there, even a wrong one | 16-08 |
| linker script and the dot | filling a shelf, the finger points to the next free place | .data is put down on two shelves at once | 16-09 |
| attribute | stickers on the boxes for the removal firm | the compiler does not understand a misspelled one, and does not check whether it is true | 16-10 |
| C library for chips | a kitchen with open pipes and cables | a stub that does nothing is perhaps noticed only months later | 16-11 |
| program files | a removal van, a row of furniture, numbered packets | a row can have gaps, a BIN file cannot | 16-12 |
| interrupt | the doorbell while cooking | you decide when you go, the core goes at once | 16-13 |
| border to the hardware | (a rule, not an analogy) | - | 16-99 |
| GPIO port | a team of 16 workers with a list on the wall, in a dark room | a worker would complain about the dark, a port says nothing | 17-01 |
| debouncing | the cautious receptionist who notes who is in the building | a receptionist recognises the person | 17-02 |
| timer | a water wheel with a gear and a bucket that tips over | a stream changes its speed, a quartz hardly does | 17-03 |
| input capture | the photo at the finish of a race | the camera takes many photos, the timer has one place | 17-04 |
| PWM | a tap that can only be fully open or closed, and a bucket | with a glass in place of a bucket, one sees every gush | 17-05 |
| RTC | the night watchman with a lamp and a clock | a watchman says when he does not know the time, an RTC shows any time | 17-06 |
| ADC | a ruler with 4096 marks | the ruler becomes shorter when the supply drops | 17-07 |
| UART frame | two people on two hills with a lamp and stopwatches | a person sees when the lamp changes, the receiver only looks at its own moments | 17-08 |
| receive ring | the letter box | a postman comes back tomorrow if the box is full | 17-09 |
| SPI | two people at a round table with 16 plates | the slave does not know that a byte is only a dummy | 17-10 |
| I2C | the cord and the bell in an old tram | with I2C, not pulling is also a message | 17-11 |
| arbitration | everybody shows a number digit by digit | two people could have the same number, two nodes must not | 17-12 |
| DMA | a porter with a list of boxes | a porter would say that there is no more room | 17-13 |
| wear levelling | a visitors' book, always the next free line | a book has an end, the flash begins again | 17-14 |
| six buses | a water pipe, a lorry, a waiter, the post, a call on the market square, a door | they are layered on top of each other | 17-15 |
| part that may fail | (a rule, not an analogy) | - | 17-99 |
| interrupt controller | the emergency room of a hospital, the nurse with the list | a nurse sees who suffers, the NVIC only knows your numbers | 18-01 |
| latency and jitter | lunch in two restaurants, 20 minutes always or 5 to 45 | one can leave a restaurant, a character is overwritten | 18-02 |
| atomic, race with a handler | the shopping list on the fridge and a photo of it | two people can wait for each other, a handler cannot wait for `main` | 18-03 |
| barrier | the assistant who puts up the red flag before the letter is finished | the compiler never asks whether somebody is watching | 18-04 |
| cache and DMA | the jar is only in the cupboard, and the porter fetches the old one from the store | - | 18-04 |
| polling, interrupt, DMA | the letter box, the postman who rings, the postman with a key and a tray | a letter waits, a character is overwritten | 18-05 |
| state machine | a board game: the square says what can happen next | in a game you roll only when it is your turn, events come at any time | 18-06 |
| layers | the restaurant: guest, waiter, cook, store, farmer | in a program one can skip a layer, and nobody notices | 18-07 |
| privileges | staff and guests in a hotel, the reception is `svc` | a guest finds the door locked, a program ends in the fault handler | 18-08 |
| malloc and static memory | a car park without marked places, and a theatre with reserved seats | in C nobody stops you from writing behind the end of an array | 18-09 |
| fixed point | paying in cents: the unit is not on the coin tray | a shop rounds rarely, a control loop a thousand times per second | 18-10 |
| CRC | the seal on the letter; the remainder of a division by 97 | a CRC can be calculated by everybody, so it only protects from accidents | 18-11 |
| watchdog | the dead man's pedal in a train, and the stone on it | a chip starts again, and the same can happen once more | 18-12 |
| fault frame and reason registers | the flight recorder | it has only the last moment, not 25 hours | 18-13 |
| MPU | the caretaker with a list of eight lines | a caretaker knows the people, the MPU only two kinds of code | 18-14 |
| rules for a dangerous device | (a rule, not an analogy) | - | 18-99 |
| tasks | one chess master, many boards; the position is what is on the stack | the master finishes a move, a scheduler interrupts in the middle | 19-01 |
| scheduler | an assistant with a list and a clock beside the chess master | the same processor does the work of the assistant | 19-02 |
| states of a task | players: on the field, on the bench, at the doctor, sent off by the coach | a coach also thinks about who is tired | 19-03 |
| rate monotonic | three appointments and one car | changing passengers takes time with a real car | 19-04 |
| queue | the hatch between kitchen and dining room, with a bell | a plate exists only once, a queue copies | 19-05 |
| mutex in an RTOS | the one key on the hook of a petrol station | one cannot see who is inside, and the lock does not know what it protects | 19-06 |
| handler and task | Ben washes the dishes and leaves a note on Anna's door; the kitchen has room for one | in a family, two people can work at the same time | 19-07 |
| neighbouring task stacks | coat racks without walls between them | an attendant would see that the rack is full | 19-08 |
| bootloader | the night porter who hands the hotel over to the day team | a porter can come back at any time, a bootloader only after a restart | 19-09 |
| update | the new bridge beside the old one | the old bridge is torn down in the end, the old program stays | 19-10 |
| signature | the seal of the king | a wax seal can be moved to another letter, a signature fits only one content | 19-11 |
| GDB, server, probe, chip | interpreters at a conference | humans notice when an answer makes no sense | 19-12 |
| MISRA C | the kitchen of a hospital with its list | the list guarantees clean food, not tasty food | 19-13 |
| error on its way up | a registered letter: somebody must sign | a letter stays the same, an error message gets longer | 20-01 |
| clean code | a shared kitchen with labelled tins | a wrong label is noticed at the first sip, a wrong comment never | 20-02 |
| trust boundary | the security check at an airport | whoever was checked stays harmless there, but a checked number can become dangerous when one calculates with it | 20-03 |
| testing with a fake | the flight simulator | the simulator was compared with real flights, the fake only with your own idea | 20-04 |
| CI | a smoke detector | a smoke detector finds every fire, CI only what somebody has written a test for | 20-05 |
| finding the slow place | the traffic jam in front of one bridge | in a jam one sees that one is standing still, a program looks equally busy everywhere | 20-06 |
| strange code | arriving in a strange city: map, one way, one building | a city map is drawn by somebody whose job it is | 20-07 |
| after this book | the driving licence | a driver practises automatically, a programmer has to look for new roads | 20-08 |
| inspecting a finished program | the inspection of a car | for cars, others have written the list | 20-99 |
| a finished device | the engineer under the bridge | a truck shows it today, a check script every night | 21-01 |

## Terms taught
| Chapter | Terms |
|---|---|
| 01-01 | program, source code, compiler, standard library, input and output, function, main, braces, printing, statement, backslash, escape sequence (`\n`, `\"`, `\\`), [Expert] C standard |
| 01-02 | editor, terminal, command, prompt, operating system, Linux, Ubuntu, WSL (Windows), virtual machine, `sudo`, `apt`, option, `cd`, `ls`, `*` and `..` in names, `./name`, edit-save-compile-run loop, VS Code extension, IDE, firmware (one line), [Deeper] container, Clang, Arm and x86-64 |
| 01-03 | argument, shell (`bash`), working directory, path, absolute and relative path, home folder (`~`), `.`, `pwd`, `mkdir`, `touch`, `cp`, `mv`, `cat`, `rm`, `rm -r`, `ls -F`, exit status, `echo`, `$?`, `&&`, Tab, Ctrl+C, `--help`, `man`, [Deeper] hidden files, `ls -a`, `ls -l`, r/w/x, `>`, `>>`, [Expert] `EXIT_SUCCESS`, `EXIT_FAILURE`, `stdlib.h`, implementation-defined |
| 01-04 | processor, memory (RAM), storage, machine code, building, process, `ps`, PID, core, byte as a unit, `wc -c`, code after `return` does not run, [Deeper] assembly, `objdump`, `sleep 60 &` |
| 01-05 | line, column, kind, reason; error, warning, fatal error, note, token, linker, `undefined reference`, `clear`, [Deeper] `-fmax-errors=1`, `-Werror`, [Expert] diagnostic |
| 01-06 | bit, decimal, binary, place value, byte (0 to 255), hexadecimal, `0x`, `od -An -tx1`, `$((2#1101))`, `printf '%x'` in the shell, ASCII (one line), kilobyte, [Deeper] KiB, [Expert] octal, permissions as 755 |
| 01-07 | input and output of a problem, algorithm, tracing, off-by-one error, [Deeper] pseudocode, flowchart |
| 01-08 | assembly language, Unix, kernel, portability, C standard, ISO, C89 to C23, extension, open source, Clang, MSVC, [Deeper] trigraph, [Expert] implementation, conforming, hosted, freestanding |
| 02-01 | variable, declaration, type, `int`, assignment, `%d`, initialising, uninitialised, definition (in GCC messages), lvalue, left operand, undefined behaviour (named), address (ignore until Part 6) |
| 02-02 | comment (`//`, `/* */`), commenting out, indentation, identifier, keyword, data sheet, [Deeper] reserved names, [Expert] digraphs, `iso646.h` |
| 02-03 | format string, format specifier, `%f %s %c %x %%`, string, width, field, flags `-` and `0`, precision, argument of a function, `double` (named), [Deeper] `+`, space, `#`, `*`, `puts`, value of `printf` |
| 02-04 | operator, operand, expression, integer division, remainder, modulo, precedence, compound assignment, increment, decrement, `-fsanitize=undefined`, [Deeper] negative remainders, `++x` and `x++` |
| 02-05 | `double`, floating-point number, literal, `1.5e3`, cast, rounding with + 0.5, [Expert] IEEE 754 |
| 02-06 | `char`, character constant, ASCII, `'\t'`, `'\''`, `'\0'`, digit minus `'0'`, [Deeper] all escapes, `\x41`, `\101`, [Expert] signed or unsigned `char` |
| 02-07 | comparison operators, true, false, `bool`, `stdbool.h`, header, [Expert] `_Bool` |
| 02-08 | undefined, unspecified, implementation-defined, overflow, optimising, `-O2`, sanitizer, [Deeper] constraint, [Expert] `-fwrapv` |
| 03-01 | condition, block, `if`, `else`, `else if`, hysteresis, [Deeper] expression statement, compound statement, null statement, dangling else |
| 03-02 | logical operators, `&& \|\| !`, short circuit, guard, De Morgan's law, conditional operator, plausibility check, `-Wlogical-op` |
| 03-03 | `scanf`, `&` (place, address), checking the result, `EOF`, Ctrl+D, white space, `%lf`, `" %c"`, leftover input, [Deeper] `echo ... \| ./prog`, `<` |
| 03-04 | `switch`, `case`, label, `default`, fall-through, state machine (named), [Deeper] `/* fall through */`, block after a label |
| 03-05 | loop, body, iteration, start/condition/step, `while`, `do ... while`, `getchar`, input validation loop, endless loop, watchdog (named), `head -n 4` |
| 03-06 | `for`, head of a loop, `i`, factorial, [Deeper] `for (;;)`, two counters |
| 03-07 | nested loops, outer and inner loop, `break` in loops, `continue`, prime number, `timeout 1` |
| 03-08 | loop invariant, timeout, [Deeper] `goto`, label, spaghetti code, [Expert] loop unrolling, Duff's device |
| 04-01 | call, parameter, argument, `return`, result, `void`, side effect |
| 04-02 | declaration and definition of a function, prototype, pass by value, copy |
| 04-03 | scope, lifetime, local, global, shadowing, `-Wshadow`, call stack |
| 04-04 | `assert`, test case, edge case, top-down, [Deeper] `NDEBUG` |
| 04-05 | recursion, base case, stack overflow |
| 04-06 | `short`, `long`, `long long`, `unsigned`, `limits.h`, `stdint.h`, `sizeof`, `size_t`, suffixes U, L, LL |
| 04-07 | two's complement, sign bit, wrap-around, signed overflow |
| 04-08 | promotion, usual arithmetic conversions, `-Wconversion` |
| 04-09 | range check before a conversion, saturating |
| 04-10 | full precedence table, order of evaluation, side effect, sequence point |
| 04-11 | lvalue, constant expression, `enum` constants, `const`, `#define`, `_Static_assert` |
| 04-12 | `& \| ^ ~ << >>`, mask, set, clear, flip, test a bit, bit field by hand |
| 04-13 | sign, exponent, mantissa, `float`, `long double`, rounding error, cancellation, tolerance, IEEE 754 |
| 04-14 | infinity, NaN, `math.h`, `isfinite`, `isnan`, `isinf`, `float.h`, `%e`, `%g`, [Deeper] subnormal, [Expert] `%a` |
| 04-15 | storage duration, automatic, `static`, `extern`, linkage, [Deeper] `auto`, `register`, [Expert] temporary lifetime |
| 04-99 | refactoring, state |
| 05-01 | crash, signal, SIGSEGV, SIGFPE, SIGABRT, `-g`, AddressSanitizer, debugger, GDB (`run`, `backtrace`, `frame`, `print`, `break`, `next`, `step`, `continue`), breakpoint, `stderr`, [Deeper] watchpoint, valgrind, [Expert] core dump |
| 05-02 | array, element, index, initialiser with zeros, `sizeof a / sizeof a[0]`, out of bounds, histogram, [Deeper] designated initialiser |
| 05-03 | decay, array and length, `const` parameter, `size_t` for lengths, search, filter, selection sort, `NULL` (named), [Deeper] lookup table, [Expert] `static` in a parameter |
| 05-04 | grid, row order, `int g[][COLS]`, neighbours, [Deeper] cache, variable-length array |
| 05-05 | string, null character, string literal, `const char *`, buffer, buffer overflow, [Deeper] joining literals, all escape sequences |
| 05-06 | length and size, safe copy, compare, grid of words, `%7s`, [Deeper] timing attack, [Expert] `strncpy`, `strlcpy` |
| 05-99 | ring buffer |
| 06-01 | address, `&`, pointer, dereferencing, `*`, `%p`, `NULL`, wild pointer, dangling pointer |
| 06-02 | pointer parameter, out parameter, [Deeper] XOR swap, [Expert] pass by reference |
| 06-03 | pointer arithmetic, place behind the end, `ptrdiff_t`, `%td`, half-open range, merge |
| 06-04 | decay in full, `extern int a[]`, `%.*s`, [Deeper] `static` in brackets |
| 06-05 | pointer to const, const pointer, const correctness, `-Wcast-qual` |
| 06-06 | pointer to pointer, "fetch, work, store", array of pointers, ragged, `argc`, `argv`, [Deeper] list with `NULL` at the end |
| 06-07 | right-left rule, pointer to array, `typedef`, [Expert] variably modified types |
| 06-08 | function pointer, callback, table of functions, handler, [Deeper] state machine with functions |
| 06-09 | `void *`, bytes with `unsigned char *`, context of a callback, [Deeper] `uintptr_t`, [Expert] provenance |
| 06-10 | `string.h`: `strlen strcmp strncmp strcpy strcat strchr strrchr strstr strncpy`, `ctype.h`, [Deeper] `strcspn strspn strpbrk` |
| 06-11 | `memcpy memmove memset memcmp memchr`, overlap, [Deeper] `restrict` |
| 06-12 | `snprintf`, `sscanf`, `%[^;]`, `strtok`, POSIX, `-std=gnu17`, [Expert] Annex K |
| 06-13 | `fgets`, `stdin`, `strtol`, `errno`, `ERANGE`, `read_line`, `parse_int`, `read_int`, `strtod` |
| 06-14 | Unicode, code point, encoding, UTF-8, continuation byte, `\r\n`, BOM, [Expert] UTF-16, UTF-32 |
| 06-15 | `wchar_t`, `L""`, locale, `setlocale`, `mbstowcs`, `wcstombs`, `towupper`, [Deeper] `uchar.h` |
| 06-99 | command-line tool, options, streaming |
| 07-01 | code, read-only data, data, BSS, heap, stack, `size`, [Deeper] `/proc/self/maps` |
| 07-02 | `malloc`, `calloc`, `free`, `stdlib.h`, states of memory, `copy_of`, merge sort |
| 07-03 | `realloc`, capacity, doubling, size overflow, `reallocarray` |
| 07-04 | owner, borrow, give away, take; leak, use after free, double free; Valgrind report, `goto cleanup` |
| 07-05 | stack frame, return address, stack pointer, calling convention, `-fstack-usage`, `alloca`, high-water mark, [Deeper] canary, ASLR, guard page |
| 07-06 | header, first fit, splitting, joining, fragmentation, arena, pool (named) |
| 07-07 | alignment, `_Alignof`, `_Alignas`, `max_align_t`, `aligned_alloc`, `-Wcast-align=strict`, `read_u16`, `read_u32` |
| 07-08 | cache, cache line, locality, virtual and physical address, page, `clock()` |
| 07-99 | hex dump, `fread` (first use) |
| 08-01 | `struct`, member, tag, dot, array of structures |
| 08-02 | `->`, struct as copy or address, shallow and deep copy, `struct int_list` with functions |
| 08-03 | designated initialiser, compound literal, `typedef`, namespace of tags |
| 08-04 | `enum` type, flag, `1u << n`, `-Wswitch`, table of names, [Deeper] state machine as a table |
| 08-05 | `union`, tagged union, anonymous member, [Deeper] looking at bits, [Expert] trap representation |
| 08-06 | padding, `offsetof`, `packed`, AoS and SoA, serialising by hand, ABI (named) |
| 08-07 | bit-field, unit, memory location |
| 08-08 | incomplete type, opaque type, handle, linked list, `next` |
| 08-09 | flexible array member, `container_of`, intrusive list, `#define` with parameters (only used) |
| 08-10 | memory pool, free list, chunk, pattern filling, [Deeper] handle with generation |
| 09-01 | lexer, token, parser, syntax tree, GIMPLE, constant folding, error and warning |
| 09-02 | abstract machine, as-if rule, observable behaviour, dead store, `-O2`, `-Og`, `-Os`, `volatile` (first look) |
| 09-03 | `-E`, `-S`, `-c`, translation unit, object file, linker, `-lm`, translation phases |
| 09-04 | symbol, `nm`, relocation, `objdump -dr`, tentative definition, `-fno-common`, weak symbol |
| 09-05 | static and dynamic linking, `ldd`, loader, `_start`, runpath, `strace`, `NDEBUG`, constructor, `atexit`, visibility |
| 09-06 | inlining, `static inline`, `extern inline` |
| 09-07 | header file, include guard, `#pragma once`, `-I`, module |
| 09-08 | forward declaration, self-contained header, `-fsyntax-only`, `-MM` |
| 09-09 | external, internal, no linkage; scope; `extern` in a header |
| 09-10 | function-like macro, `do { } while (0)`, `ARRAY_SIZE`, `#undef`, [Deeper] `_Generic`, statement expression |
| 09-11 | `#`, `##`, `__FILE__`, `__LINE__`, `__func__`, `__VA_ARGS__`, X-macro |
| 09-12 | `#if`, `#ifdef`, `defined`, `#error`, `-D`, predefined macros, feature test macros, `#pragma`, `#line` |
| 09-13 | cohesion, coupling, information hiding, semantic versioning |
| 09-14 | `ar`, `-fPIC`, `-shared`, `-L`, `-l`, `pkg-config`, soname |
| 09-15 | `errno` in full, `strerror`, `perror`, error styles |
| 09-16 | stream, `fopen` modes, `fclose`, `ferror`, `feof`, `ungetc`, `fscanf` |
| 09-17 | full, line and no buffering, `fflush`, `setvbuf`, `fsync` (named), orientation |
| 09-18 | `fwrite`, `fread`, `fseek`, `ftell`, `rewind`, `rename`, `tmpfile`, safe replacing |
| 09-19 | format, serialising, little-endian, big-endian, network byte order, identification, version, checksum, CRC (named), `%.17g`, [Deeper] TLV blocks, fuzzing (named) |
| 09-20 | option, switch, `--`, usage line, exit status 2, environment variable, `getenv`, `$NAME`, `export`, `unset`, `env -i`, `setenv`, `system` (first use), script, [Deeper] `getopt`, `optarg`, `optind`, symbolic link |
| 10-01 | the 29 headers of C17, `man 3`, SYNOPSIS, `static_assert`, `INT16_MAX`, `SIZE_MAX`, `uint_least16_t`, `uint_fast16_t`, `div`, `labs`, `stddef.h`, saturating, reserved names, [Deeper] hosted, freestanding, `__has_include` |
| 10-02 | `isxdigit`, `isblank`, `isprint`, `isgraph`, `iscntrl`, control character, set of characters, `strspn`, `strcspn`, `strpbrk`, trimming, [Deeper] `strtok_r`, `strcoll`, `strxfrm` |
| 10-03 | `strtoll`, `strtoul`, `strtoull`, `strtof`, `strtold`, `atoi`, base 0, `HUGE_VAL`, `SCNu8`, `INT64_C`, `intmax_t`, `%jd`, `strtoimax`, [Deeper] `%.17g` and `%a` round trip, `0b` in C23 |
| 10-04 | `sqrt`, `cbrt`, `pow`, `hypot`, `fmod`, `fmax`, `fmin`, `log`, `log10`, `log2`, `exp`, sine, cosine, radians, `asin`, `floor`, `ceil`, `trunc`, `round`, `lround`, `nearbyint`, domain error, range error, `EDOM`, [Deeper] `log1p`, `expm1`, `fma`, `atan2`, `modf`, `frexp`, `ldexp`, `copysign`, `nextafter`, `remainder` |
| 10-05 | `rand`, `srand`, seed, state, pseudo-random, `RAND_MAX`, `time(NULL)`, modulo bias, `random_below`, `random_between`, shuffling, `getrandom`, [Deeper] Monte Carlo, xorshift |
| 10-06 | `qsort`, comparison function, several criteria, stable, `bsearch`, key, binary search in the library, [Deeper] index of pointers, `qsort_r` |
| 10-07 | epoch, UTC, `time_t`, `struct tm`, `gmtime`, `localtime`, `TZ`, `strftime`, `mktime`, summer time, `difftime`, year 2038, `timespec_get`, leap second, tick counter with `now - start`, ISO 8601, [Deeper] checking a date |
| 10-08 | `exit` in full, `atexit`, order at the end, `abort`, `quick_exit`, `_Exit`, `system` in full, `WIFEXITED`, `WEXITSTATUS`, command injection, safe state, `"wx"`, [Expert] `_Noreturn` |
| 10-09 | `setlocale` categories, `localedef`, `LOCPATH`, `LC_ALL`, `LC_NUMERIC`, `strcoll`, `strxfrm`, `wctype.h`, `iswctype`, `wcs...` functions, `wcstok`, `swprintf`, `%*s`, [Deeper] `localeconv`, `newlocale`, `uselocale` |
| 10-10 | variadic function, `va_list`, `va_start`, `va_arg`, `va_end`, default argument promotions, end mark, `vprintf`, `vfprintf`, `vsnprintf`, attribute `format`, `%n`, foreign format, [Deeper] `va_copy`, `asprintf` |
| 10-11 | complex number, `double complex`, `I`, `creal`, `cimag`, `cabs`, `carg`, `conj`, `csqrt`, `cexp`, floating-point environment, `feclearexcept`, `fetestexcept`, `FE_DIVBYZERO`, `fesetround`, `fegetround`, interval arithmetic, `tgmath.h`, [Deeper] discrete Fourier transform |
| 10-99 | journal, median, spread (standard deviation), simulated clock, time as a parameter |
| 11-01 | `-save-temps`, `a.out`, groups of warnings, `-Q --help=warnings`, `-Wformat=2`, `-Wfloat-equal`, `-Wno-...`, `-Werror=...`, `(void)name;`, `#pragma GCC diagnostic`, `__STDC_VERSION__`, `__STRICT_ANSI__`, default `-std` of each GCC, stray character, [Deeper] `-isystem`, `-pedantic-errors`, `#warning` |
| 11-02 | `-O` levels measured, `-O9`, `strip`, `<optimized out>`, search order of headers, `-H`, `-D` with default and text, `-U`, `-DNDEBUG`, `-fsanitize` combinations, `-fno-sanitize-recover=all`, `-Ofast`, [Deeper] `-march=native`, `-g3`, `-fno-omit-frame-pointer`, `ASAN_OPTIONS` |
| 11-03 | flash = text + data, `nm -S --size-sort`, `objdump -h`, section, `-ffunction-sections`, `-fdata-sections`, `--gc-sections`, `--print-gc-sections`, map file, `-static`, `-s`, `-flto`, `-Wlto-type-mismatch`, PIC and PIE, `--undefined=`, newlib-nano (named) |
| 11-04 | `-fstack-protector-strong`, `_FORTIFY_SOURCE`, `-pie`, relro, cross-compiling, `arm-none-eabi-gcc`, `-mcpu`, `-mthumb`, FPU, `-mfpu`, `-mfloat-abi` (soft, softfp, hard), hosted and freestanding, `-ffreestanding`, `-nostdlib`, `libgcc`, `-Wstack-usage=`, `-Wdouble-promotion`, four sets of options, [Deeper] `-fhardened`, `-march`, `-mtune` |
| 11-05 | `make`, Makefile, target, prerequisite, recipe, tab, `$(NAME)`, `CC`, `CFLAGS`, `CPPFLAGS`, `LDFLAGS`, `LDLIBS`, `$$`, `@`, `all`, `clean`, `.PHONY`, `-n`, `-B`, `-j`, `-f`, [Deeper] built-in rules, [Expert] `:=`, `?=`, `+=` |
| 11-06 | pattern rule, `%`, stem, `$@`, `$<`, `$^`, `$(wildcard)`, replacement, `$(info)`, prerequisites behind `\|`, `-MMD -MP`, `.d` files, `-include`, `MODE ?=`, `ifeq`, `--trace`, messages of make, [Deeper] `$(shell)`, `.DELETE_ON_ERROR`, `ccache` |
| 11-07 | CMake, `CMakeLists.txt`, generator, configure and build, `-S`, `-B`, `cmake --build`, `project`, `set`, `add_executable`, `target_compile_options`, `target_compile_definitions`, target, `CMAKE_BUILD_TYPE`, Debug, Release, RelWithDebInfo, MinSizeRel, Ninja, `--verbose`, [Deeper] `CMakeCache.txt` |
| 11-08 | `add_library`, `target_link_libraries`, `target_include_directories`, PRIVATE, INTERFACE, PUBLIC, `add_subdirectory`, `find_package`, `ALIAS`, `pkg_check_modules`, `IMPORTED_TARGET`, topological sorting, [Deeper] object library, `--graphviz` |
| 11-09 | `option`, `set(... CACHE ...)`, `if()`, `-LH`, CTest, `add_test`, `BUILD_TESTING`, `#undef NDEBUG`, `PASS_REGULAR_EXPRESSION`, `--output-on-failure`, JSON, `CMakePresets.json`, workflow, `compile_commands.json`, clangd, continuous integration, [Deeper] `ctest -R`, `WILL_FAIL`, `TIMEOUT`, `configure_file` |
| 11-10 | toolchain file, cross-compiling with CMake, `CMAKE_SYSTEM_NAME Generic`, `CMAKE_TRY_COMPILE_TARGET_TYPE`, prefix, `cmake --install`, `install(...)`, generator expression, `CMAKE_PREFIX_PATH`, `FetchContent`, tag, hash, `add_custom_command`, common CMake errors, [Deeper] CPack |
| 11-11 | version control, Git, repository, commit, `git init`, `status`, `add`, `commit`, `log`, `diff`, staging area, `HEAD`, `restore`, `revert`, `show`, branch, `switch`, `merge`, conflict, `.gitignore`, remote, `clone`, `push`, `pull`, `git describe`, [Deeper] `blame`, `bisect`, `stash`, `add -p`, `--amend`, `tag`, [Expert] three-way merge |
| 11-99 | reproducible build, `cmp`, `CMAKE_CROSSCOMPILING`, `message(STATUS)`, `return()` in CMake, `git mv`, `-ffile-prefix-map`, layers as libraries |
| 12-01 | done, expected, got; a check script; making the input small; bisecting input, code and history; `git bisect run`; guess and prediction; Heisenbug; [Deeper] delta debugging, `cvise` |
| 12-02 | short forms, `print` with `/x`, `/t` and `@`, `x/8xb`, `ptype`, `info locals`, conditional breakpoint, `tbreak`, `ignore`, `watch`, `watch -l`, `rwatch`, hardware watchpoint, `up`, `down`, `finish`, `until`, `set var`, `dprintf`, `commands`, `-x`, `gdb -p`, debug probe, [Deeper] `record`, `reverse-continue`, `catch` |
| 12-03 | reading a backtrace, frames that are still open, core dump, `ulimit -c`, `core_pattern`, `gcore`, `backtrace()`, `signal(SIGSEGV, ...)` (first use), `addr2line`, system call, `strace -e trace=`, `-p`, `-c`, fault handler (named), [Deeper] `strace -k`, `inject` |
| 12-04 | precondition, postcondition, invariant, `assert(x && "text")`, `assert(!"text")`, log, log level, `log.h` with `log_warn` and others, `LOG_BUILD_LEVEL`, exchangeable clock, `unreachable()` (named), flight recorder |
| 12-05 | unit test, prepare, act, compare, `check.h` with `CHECK`, `CHECK_INT`, `check_result`, test-driven development, classes and borders, table of cases, mutation testing, separating deciding from doing, fake, `foreach` in CMake, [Deeper] tests with chance, property |
| 12-06 | code coverage, `--coverage`, `gcov`, `.gcda`, `#####`, branch, `gcov -b`, fuzzing, fuzzer, blind and guided, `-fsanitize-coverage=trace-pc`, pool of inputs, [Deeper] libFuzzer, AFL++, dictionary, corpus, MC/DC |
| 12-07 | static analysis, `gcc -fanalyzer`, events of a message, CWE, `cppcheck`, `clang-tidy`, `.clang-tidy`, `NOLINTNEXTLINE`, false alarm, linter, `CMAKE_C_CPPCHECK`, dead store, [Deeper] symbolic execution, attributes `malloc(f, 1)`, `nonnull`, `warn_unused_result`, [Expert] sound, MISRA C (name only) |
| 12-08 | dynamic analysis, the five answers of an ASan report, "N bytes after M-byte region", `SUMMARY`, `--track-origins=yes`, `0xBEBEBEBE`, `UBSAN_OPTIONS=print_stacktrace=1`, `ASAN_OPTIONS=detect_leaks=0`, MemorySanitizer (name), guard zone, [Deeper] shadow memory, red zone, [Expert] Helgrind, Massif, Callgrind (names) |
| 12-99 | option `-l`, library `support`, `THERMOSTAT_ANALYZE`, `valgrind --track-fds=yes`, `ulimit -n`, planted mistakes, estimate of what is left |
| 13-01 | implementation, locale-specific, extension, `-pedantic-errors`, `gcc -dM -E`, hosted and freestanding, `__STDC_HOSTED__`, C2Y (name), [Deeper] Annex F and J, `__STDC_IEC_559__`, [Expert] strictly conforming, conforming |
| 13-02 | catalogue of undefined behaviour, check before the operation, `__builtin_add_overflow`, `INT_MIN / -1`, `-fno-aggressive-loop-optimizations`, [Deeper] `__builtin_unreachable`, value ranges, [Expert] constraint, Annex L |
| 13-03 | object representation, type punning, parts of a `float`, trap representation (C23: non-value representation), [Deeper] next `double`, ULP, `nextafter`, [Expert] value bits, padding bits |
| 13-04 | alias, strict aliasing, effective type, first member rule, `-fno-strict-aliasing`, `-Wstrict-aliasing=2`, [Expert] `may_alias`, TypeSanitizer (name) |
| 13-05 | compatible types, composite type, `-flto` for comparing types, `_Generic` in detail, [Deeper] checking a type, guarded `COUNT`, [Expert] rules for structures in two files |
| 13-06 | field (position, width), `x & (x - 1)`, `x & -x`, `__builtin_popcount`, `ctz`, `clz`, power-of-two tricks, rotation, RGB565, [Deeper] SWAR, [Expert] sign extension of a field |
| 13-07 | what `volatile` promises, `const volatile`, `volatile T *` and `T *volatile`, read-to-clear registers, reading 64 bits in two halves, [Deeper] compiler barrier, `READ_ONCE` |
| 13-08 | `restrict` in full, `-Wrestrict`, `overlap()` with `uintptr_t`, the four forms of `inline`, `nm` letters `T`, `t`, `U`, [Deeper] `restrict` in a block |
| 13-09 | signal, handler, `SIGINT`, `SIGTERM`, `raise`, `SIG_IGN`, `SIG_DFL`, `volatile sig_atomic_t`, async-signal-safe, `signal` resets with -std=c17, race (first look), [Deeper] `pause` |
| 13-10 | `setjmp`, `longjmp`, `jmp_buf`, which variables survive, the permitted forms, `#line`, [Deeper] a chain of marks |
| 13-11 | thread, `thrd_create`, `thrd_join`, data race, mutex, critical section, `-fsanitize=thread` with a header for GCC, check then act, merge sort with threads, [Deeper] false sharing, [Expert] happens before |
| 13-12 | deadlock, order of locks, condition variable, `cnd_wait` in a `while`, producer and consumer, `call_once`, `_Thread_local`, `mtx_trylock`, [Deeper] `cnd_timedwait`, [Expert] spurious wakeup, starvation |
| 13-13 | atomic, `atomic_int`, `atomic_load`, `atomic_store`, `atomic_exchange`, `atomic_fetch_add`, compare-and-exchange (weak, strong), lock-free, [Deeper] `atomic_flag`, spinlock, [Expert] ABA problem |
| 13-14 | store buffer, memory order, `_explicit`, relaxed, release, acquire, seq_cst (default), fence, `atomic_signal_fence`, double-checked locking, queue without a lock for two, [Deeper] synchronizes with, happens before |
| 13-15 | instruction, register, label, calling convention, ABI, link register, `lea`, usual tricks of the compiler, `objdump -d -S`, [Deeper] frame with -O0, [Expert] red zone of the ABI |
| 13-16 | inline assembly, `__asm__`, template, operand, constraint (`r`, `a` to `d`, `m`, `i`, `=`, `+`, `=&`), clobber, `"cc"`, flags, `"memory"`, `__asm__ volatile`, AT&T notation, `cpuid`, `rdtsc`, `wfi`, `cpsid i`, `primask`, critical section with interrupts, CMSIS, intrinsic, `<cpuid.h>`, [Deeper] `asm inline`, a function in a `.s` file, [Expert] `"=@cco"`, `asm goto`, basic asm |
| 13-17 | `g++`, overloading, name mangling, `c++filt`, `extern "C"`, `__cplusplus`, `-x c++`, `-Wc++-compat`, rules for the border (types, memory, exceptions), `sizeof 'A'`, `const` outside of functions in C++, [Deeper] callbacks, [Expert] language linkage |
| 13-18 | `-std=c23`, `-std=c2x`, digit separator, binary numbers, `%b`, `bool` as a keyword, `nullptr`, `nullptr_t`, `static_assert`, `alignas`, `alignof`, `thread_local`, `= {}`, parameter without a name, code for two standards, `-fsyntax-only` |
| 13-19 | `constexpr`, `auto` for the type of the value, `typeof`, `typeof_unqual`, underlying type, `enum name : type`, `_BitInt(N)`, `BITINT_MAXWIDTH`, `wb`, `uwb`, FPGA, rolling code, [Deeper] `_Decimal64`, `dd` |
| 13-20 | attribute, `[[nodiscard]]`, `[[deprecated]]`, `[[maybe_unused]]`, `[[fallthrough]]`, `[[noreturn]]`, `[[gnu::...]]`, `#embed` with `limit`, `prefix`, `suffix`, `if_empty`, `-E -P`, `xxd -i`, `#elifdef`, `#warning`, `__has_include`, `__has_embed`, `__has_c_attribute`, `__VA_OPT__`, `unreachable()`, [Deeper] `[[unsequenced]]`, `[[reproducible]]` |
| 13-21 | glibc, `ldd --version`, `ckd_add`, `ckd_sub`, `ckd_mul`, `<stdbit.h>`, `stdc_count_ones` and others, `__STDC_ENDIAN_NATIVE__`, `strndup`, `memccpy`, `memset_explicit`, `free_sized`, `%w32d`, `%b`, `char8_t`, [Deeper] `timegm`, `roundeven` |
| 13-22 | `()` as `(void)`, K&R style, `-Wstrict-prototypes`, `-Wold-style-definition`, `realloc(p, 0)` undefined, structures with the same content, `MAYBE(type)`, `strchr` with `const`, label at the end of a block, two's complement fixed for storing, C2Y, [Deeper] `fmaximum`, `fmaximum_num`, `DBL_NORM_MAX` |
| 13-99 | frame, start byte, CRC, polynomial (name), packer, decoder, failed flag that remains set, encode again as a test, ping of death |
| 13-23 | four parts of a declaration, declarator, storage-class specifier (first in 04-15), type qualifier (first in 04-11), data model, LP64, LLP64, ILP32, permitted combinations, left and right of the star, [Expert] declaration specifiers |
| 14-01 | logarithm, class, Big-O, O(1), O(log n), O(n), O(n log n), O(n²), O(2ⁿ), constant factor, best, worst and average case, doubling test, hidden loop, two-pointer technique, [Expert] definition with c and n₀ |
| 14-02 | dynamic array, growth factor, amortised, reserve, insert, remove with and without order, one pass with read and write place, `vector` with `item_size` and `void *`, hysteresis (named), [Deeper] `DEFINE_ARRAY` macro |
| 14-03 | node, head, pointer to the arrow (`struct node **`), `end`, walking against the cache, [Deeper] reversing, [Expert] tortoise and hare |
| 14-04 | doubly linked, `prev`, ring, sentinel, `list.h` with `struct link`, intrusive list in full, several hooks, walking with removal, LRU, round robin, [Deeper] splice, [Expert] XOR list, `hlist` |
| 14-05 | stack, push, pop, LIFO, queue, enqueue, dequeue, FIFO, reverse Polish notation, what to do when it is full, deque, priority queue (named), shunting-yard, [Deeper] queue of two stacks |
| 14-06 | full or empty (three solutions), counters that run on, power of two, giving up the oldest one, producer, consumer, SPSC with atomics, testing with small counters, [Deeper] blocks in two pieces, [Expert] false sharing of the counters |
| 14-07 | key, value, hash, hash function, FNV-1a, collision, chaining, load factor, growing with new places, seed, perfect hash, `gperf`, [Deeper] open addressing, linear probing, tombstone |
| 14-08 | binary tree, root, child, parent, leaf, inner node, height, subtree, binary search tree, traversal (pre-order, in-order, post-order), sibling, `child` and `sibling`, B-tree (named), [Deeper] walk with an own stack |
| 14-09 | balanced, AVL tree, rotation, red-black tree, heap (as a tree in an array), rising, sinking, priority queue, the k largest, [Deeper] heapsort, [Expert] timer wheel |
| 14-10 | linear search, invariant of a search, half-open range, `first_at_least` (`lower_bound`), searching over possible answers, interpolation in a table, [Deeper] interpolation search, galloping, `strstr` by hand, [Expert] Eytzinger order |
| 14-11 | insertion sort, merge sort, quicksort, pivot, introsort, stable in full, median against spikes, [Deeper] counting sort, radix sort, quickselect (exercise) |
| 14-12 | graph, node, edge, neighbour, directed, weight, adjacency matrix, adjacency list, breadth-first, depth-first, connected component, three states, topological sorting in full, [Deeper] Dijkstra's algorithm, [Expert] union-find |
| 14-99 | thermostat 9: module `ring` (arithmetic only), events in place of return values, flight recorder `recent`; top k with table and heap |
| 15-01 | kernel, system call in full, POSIX, file descriptor, `open`, `read`, `write`, `close`, `ssize_t`, `O_` flags, lowest free number, `/dev/null`, `ulimit -n`, `/proc/PID/fd`, `man 2`, [Deeper] `lseek`, `dup`, `unlink`, [Expert] raw system call, vDSO |
| 15-02 | partial read and write, `EINTR`, `read_all`, `write_all` (io.h, io.c), stream without borders, length first, `alarm`, first look at `sigaction`, [Deeper] `strace -e inject`, `/dev/full`, [Expert] `EAGAIN`, `O_NONBLOCK`, `PIPE_BUF`, `writev` |
| 15-03 | owner, group, permissions, `chmod`, umask, `mode_t`, `stat`, `fstat`, `lstat`, `S_ISDIR`, inode, hard link, symbolic link, `opendir`, `readdir`, `mkdir`, `rmdir`, `rename`, `O_EXCL`, TOCTOU, `mkstemp`, [Expert] setuid, sticky bit, `openat`, `fsync` for folders |
| 15-04 | process, PID, parent, child, `fork`, `wait`, `waitpid`, `WIFEXITED`, `execvp`, `_exit`, 127 and 128 + signal, zombie, orphan, `WNOHANG`, `system`, `chdir`, fork bomb, [Deeper] copy on write, [Expert] `posix_spawn`, `O_CLOEXEC`, `clone`, namespaces |
| 15-05 | `pipe`, writing and reading end, `dup2`, `execlp`, redirection, `SIGPIPE`, `EPIPE`, `popen`, `PIPESTATUS`, [Deeper] FIFO, `fcntl`, [Expert] `pipe2`, `splice`, `socketpair`, `pipefail` |
| 15-06 | `sigaction`, `SA_RESTART`, signal mask, `sigprocmask`, `sigsuspend`, `sigwait`, `sigtimedwait`, `SIGCHLD`, `SIGUSR1`, `SIGHUP`, `kill`, `setitimer`, [Deeper] self-pipe, `signalfd`, `SA_SIGINFO`, [Expert] `pthread_sigmask`, real-time signals, `sigaltstack`, `pidfd_open` |
| 15-07 | `pthread_create`, `pthread_join`, `strerror(error)`, `PTHREAD_MUTEX_INITIALIZER`, `pthread_rwlock_t`, attributes, `PTHREAD_MUTEX_ERRORCHECK`, stack size, thread pool, [Deeper] `pthread_sigmask`, `CLOCK_MONOTONIC` for conditions, [Expert] cancel, detach, robust mutex, futex |
| 15-08 | `mmap`, `munmap`, `MAP_SHARED`, `MAP_PRIVATE`, `MAP_ANONYMOUS`, `MAP_FAILED`, `ftruncate`, `SIGBUS`, `msync`, semaphore, `sem_post`, `sem_wait`, `shm_open`, `/proc/PID/maps`, driver (first mention), [Expert] `mprotect`, guard page, page fault, `memfd_create` |
| 15-09 | IP address, port, localhost, TCP, client, server, protocol, `socket`, `connect`, `bind`, `listen`, `accept`, `htons`, `inet_pton`, `setsockopt`, `SO_REUSEADDR`, `SO_RCVTIMEO`, `MSG_NOSIGNAL`, net.h and net.c, `nc`, `ss`, [Deeper] `getaddrinfo`, HTTP by hand, [Expert] `shutdown`, `TCP_NODELAY` |
| 15-10 | UDP, datagram, `sendto`, `recvfrom`, `recv`, packing a message byte by byte, running number, repeating with growing pauses, `tc netem`, [Deeper] broadcast, multicast, `connect` with UDP, [Expert] `SO_RCVBUF`, `MSG_TRUNC`, DTLS, stop and wait (challenge) |
| 15-11 | `poll`, `POLLIN`, `POLLOUT`, `POLLHUP`, event loop, `MSG_DONTWAIT`, appointments with `next += 100`, `select`, `epoll`, [Deeper] level- and edge-triggered, [Expert] `ppoll`, `EPOLLEXCLUSIVE`, io_uring |
| 15-12 | `CLOCK_BOOTTIME`, `CLOCK_PROCESS_CPUTIME_ID`, `nanosleep`, `clock_nanosleep` with `TIMER_ABSTIME`, serial port, baud rate, start and stop bit, 8N1, parity, line discipline, raw and cooked mode, `termios`, `cfmakeraw`, serial.h and serial.c, `openpty`, [Deeper] `timerfd`, `ICANON`, `ECHO`, [Expert] `VMIN`, `VTIME`, RS-485 |
| 15-13 | `dlopen`, `dlsym`, `dlerror`, `dlclose`, `RTLD_NOW`, plugin.h with version and table of functions, `ioctl`, `TIOCGWINSZ`, `FIONREAD`, `SIOCGIFADDR`, `SIGWINCH`, [Deeper] `_IOR`, `LD_PRELOAD`, `RTLD_NEXT`, [Expert] `-rdynamic`, constructor in libraries |
| 15-14 | driver, kernel module, `struct file_operations`, `copy_from_user`, `copy_to_user`, `__user`, box.h, character and block devices, major and minor, `/sys`, device tree, `compatible`, `probe`, interrupt (first explanation), [Deeper] wait queue, spinlock, top and bottom half, [Expert] oops, KASAN, eBPF |
| 15-99 | thermostat 10: module `server`, `timerfd` and `signalfd` in one loop, test from outside, process group with `setpgid`, firewall |
| 16-01 | firmware, microcontroller, core, pin, hardware register, memory-mapped I/O, QEMU, emulator, mps2-an385, board.h and sim.c (PC) or chip.c (chip), main loop without end, `-trace "led_change*"` |
| 16-02 | flash, RAM, bus, peripheral, memory map, bus fault, clock, crystal, PLL, divider, clock enabling, reset, watchdog, tiny.h (simulated chip), say.h (`say`, `say_hex`, `say_number`, `stop`), [Deeper] wait states, APB, [Expert] errata |
| 16-03 | register table, field, position and mask, `get_field`, `with_field`, reserved bits, reset value, `bfi`, `rw`, `r`, `w`, `rc_w1`, word (32 bits on Arm), [Deeper] `__builtin_ctz`, `FIELD_GET`, [Expert] bit-banding, SVD files |
| 16-04 | read-modify-write hazard, critical section, `cpsid`, `cpsie`, PRIMASK, critical.h, SET and CLEAR registers, BSRR, flag, write 1 to clear, `rc_r`, hazard.h (simulated registers), `-icount`, [Deeper] `ldrex`, `strex`, [Expert] write buffer, `dsb`, BASEPRI |
| 16-05 | register structure, reserved members, `offsetof` check, `rev`, CMSIS, `__IO`, `_Pos`, `_Msk`, HAL, LL, `NVIC_EnableIRQ` (name only), [Deeper] `volatile` at the member, [Expert] SVD |
| 16-06 | data sheet, reference manual, errata sheet, schematic, VCC, GND, resistor, LED in two ways, active low, Ohm's law, floating input, pull-up, pull-down, push-pull, open-drain, wired AND, alternate function, pins.h, [Deeper] levels, Schmitt trigger, [Expert] sum of currents |
| 16-07 | host, target, toolchain, EABI, `-mcpu`, `-mthumb`, freestanding and hosted, `-nostdlib`, libgcc, `__aeabi_...`, ELF, flash = text + data, RAM = data + bss + stack, `addr2line`, `gdb-multiarch`, `target remote`, [Deeper] unsigned `char`, short `enum`, [Expert] `--gc-sections`, `-flto`, `-mfloat-abi` |
| 16-08 | reset, vector table, `sp`, startup code, copying .data, clearing .bss, `weak`, `alias`, `used`, default function, NMI, HardFault, bootloader, `VTOR`, `.noinit`, `objcopy -O binary`, [Deeper] painting the stack, [Expert] `.init_array`, `CPACR` |
| 16-09 | `MEMORY`, `SECTIONS`, `ENTRY`, the dot, `ALIGN`, VMA, LMA, `LOADADDR`, `KEEP`, `--gc-sections`, `ASSERT`, `--print-memory-usage`, map file, names from the script only with `&`, [Deeper] sections of one's own, table from several files, `.noinit` with a check number, [Expert] `/DISCARD/`, orphan sections |
| 16-10 | attribute, frame, `noinline`, `packed` and `aligned` on a chip, unaligned access, UNALIGNED (bit 24 of the fault reason), `ldm`, `ldrd`, `-Wcast-align=strict`, `read_u32`, DMA (one line), `used` against `KEEP`, weak names and libraries, `--whole-archive`, `.ramfunc`, `RAM_CODE`, placement.ld, veneer, `interrupt`, [Deeper] `CCR`, `UNALIGN_TRP`, `-mno-unaligned-access`, [Expert] `long_call`, `retain`, `naked` |
| 16-11 | newlib, newlib-nano, syscall stub, `_write`, `_read`, `_sbrk`, `-nostartfiles`, specs file (`nano`, `nosys`, `rdimon`), `-u _printf_float`, lib.ld (`heap_begin`, `heap_end`), stubs.c, buffer of `printf` on the heap, semihosting, `bkpt 0xAB`, request 4, [Deeper] `_reent`, `__malloc_lock`, [Expert] `iprintf`, picolibc, RTT, SWO |
| 16-12 | image, BIN, HEX, record, type, checksum of a record, page, sector, erase, flash wear, SWD, debug probe, flash loader, `load`, `compare-sections`, `monitor`, OpenOCD, `--gap-fill`, `--pad-to`, read-out protection, [Deeper] joining HEX files, [Expert] UF2, ECC, XIP, option bytes |
| 16-13 | polling, interrupt, interrupt handler (ISR), SysTick CONTROL, LOAD, VALUE, systick.h (`systick_start`), eight saved registers, flag, two counters with one writer each, torn time, `now - last >= period`, overflow after 49.7 days, `wfi`, [Deeper] `cpsid` before `wfi`, [Expert] `EXC_RETURN`, `IPSR`, tail-chaining, `COUNTFLAG`, jitter |
| 16-99 | thermostat 11: board.h with chip.c, sim.c and a test board, app.c, print.c (`%T`), kept settings in `.noinit`, reset by software (`0xE000ED0C`), `__assert_func`, soft `double` (`__aeabi_d...`), `nm -S` |
| 17-01 | GPIO, port (A, B), MODE, PULL, IN, OUT, SET, CLEAR, driver, gpio.h, reg.h (`reg_write`, `reg_read`), fake (fake.h, fake.c, `fake_level`, `fake_was`), pin names in one file, scanning a keypad, [Deeper] bit-banging, slew rate, lock |
| 17-02 | bouncing, falling and rising edge, debouncing, button.h (`button_update`, `BUTTON_PRESSED`, `BUTTON_RELEASED`), event against state, long press, capacitor, [Deeper] vertical counters |
| 17-03 | timer, prescaler, reload value, round, flag, timer.h (`timer_calculate`, `timer_start`, `timer_done`), NVIC, `ISER`, startup.c with 32 more places, stopwatch, preload, [Deeper] chaining timers, spreading the remainder |
| 17-04 | period, frequency, hertz, input capture, capture register, overcapture, pulse width, duty cycle (short), measuring the time against counting, encoder, quadrature, A and B, lost step, homing, index, [Deeper] counting overflows, filter |
| 17-05 | PWM, compare register, resolution (steps, bits), pwm.h (`pwm_start`, `pwm_set`), servo, preload of the compare value, transistor (electronic switch), H bridge, dead time, gamma correction, ramp, [Deeper] dithering, edge-aligned, center-aligned, break input |
| 17-06 | RTC, `VBAT`, flip-flop, BCD, bcd.h (`from_bcd`, `to_bcd`), rtc.h (`rtc_now`), read again and compare, backup register, ppm, calibration register, alarm, UTC in the RTC, [Deeper] subseconds, waiting for the slow registers |
| 17-07 | ADC, reference voltage, resolution, channel, SAR, sampling time, adc.h (`adc_read` with a limit), sampling rate, aliasing, noise, average, median, low-pass, oversampling, DAC, internal fixed voltage, [Deeper] offset, gain, calibration with two points, INL |
| 17-08 | UART, baud rate, frame, start bit, stop bit, framing error, parity, overrun, divider and its error (2 percent), uart.h (`uart_start`, `uart_write`, `uart_read` with a time limit), 8N1, TX and RX, RS-232, [Deeper] oversampling, fractional divider, auto baud, break |
| 17-09 | serial.h (`serial_write`, `serial_read`, `serial_lost`), receive and send ring, starting the chain, put first and then look, size of the ring, flow control (RTS, CTS), RS-485, DE, TXE against TC, master and devices, Modbus, end of a message, [Deeper] one handler for all flags |
| 17-10 | SPI, shift register, master, slave, SCK, MOSI, MISO, CS, dummy byte, CPOL, CPHA, modes 0 to 3, spi.h (`spi_start`, `spi_exchange`), loopback, ID register, flash.h (`flash_id`, `flash_read`), logic analyser, [Deeper] daisy chain, quad SPI, CS by hand |
| 17-11 | bus, I2C, SCL, SDA, start, stop, address, ACK, NACK, beat, repeated start, wires.h, i2c.h (`i2c_write`, `i2c_read`, `i2c_write_read`, `i2c_recover`), scan, clock stretching, blocked bus, 9 beats, arbitration (short), multiplexer, [Deeper] EEPROM 24C02, acknowledge polling |
| 17-12 | CAN, node, dominant, recessive, identifier, arbitration, frame, CRC, ACK, bit stuffing, can.h (`struct can_frame`, `speed_pack`, `speed_unpack`), counter in a message, acceptance filter and mask, error passive, bus-off, gateway, CAN FD, OBD-II, [Deeper] load of the bus |
| 17-13 | DMA, channel, request, SOURCE, DEST, COUNT, width, dma.h (`dma_start`, `dma_request`), circular mode, half and complete, too late, receiving with an unknown length (`size - COUNT`), buffer must live long enough, [Deeper] priorities, scatter-gather |
| 17-14 | EEPROM, FRAM, cycles, lifetime, wear levelling, entry, sequence number, store.h (`store_load`, `store_save`), fake flash with a power failure at every action, compare, wait until quiet, version number of the format, bank, [Deeper] keys, compaction, LittleFS |
| 17-15 | I2S (BCK, WS, SD), SDIO, block, FatFs, USB (host, device, endpoint, descriptor, class, CDC, interface, configuration), Ethernet frame, MAC address, network stack, lwIP, BLE (advertising, TLV, service, characteristic, GATT), WLAN module, [Deeper] PCIe, configuration space, BAR, lane |
| 17-99 | thermostat 12: `thermostat_step`, keeper.c (32 entries of 8 bytes in the EEPROM, version number, check number), buttons and saving after quiet in app.c, thermometer that may fail, interrupt of the UART in chip.c, `=21.5`, `=broken`, `!warmer` in sim.c; average current and lifetime of a battery |
| 18-01 | pending, active, nvic.h (`nvic_enable`, `nvic_disable`, `nvic_trigger`, `nvic_forget`, `nvic_priority`), `ICER`, `ISPR`, `ICPR`, `IPR`, priority (smaller number wins), nesting, levels and missing lower bits, tail-chaining, late arrival, `BASEPRI`, `mrs`, `msr`, [Deeper] group, subpriority, `AIRCR`, [Expert] `ICSR`, `FAULTMASK`, sleep on exit |
| 18-02 | latency, jitter, worst case (start + longest lock + all at least as important), reentrant, deferring work, events.h (`event_put`, `event_get`, `event_lost`), upper and lower half (top half, bottom half), a pin for measuring, `DWT->CYCCNT` (name), oscilloscope (one line), [Deeper] lazy stacking |
| 18-03 | race condition, atomic on a chip, `atomic_exchange` for flag bits, read again until it fits, whoever can be interrupted has to lock, nested critical sections, question and action in one lock, testing with an interrupt at every place (`step`), [Deeper] `ldrex` loop |
| 18-04 | compiler barrier, write buffer, `dmb`, `dsb`, `isb`, barrier.h (`barrier_compiler`, `barrier_order`, `barrier_finish`, `barrier_restart`), data cache, dirty, clean, invalidate, cache.h (simulated), DTCM, lines for DMA buffers alone, double buffering, tearing, [Deeper] Normal, Device, Strongly-ordered |
| 18-05 | receive livelock, super loop, jobs.h (`struct job`, `jobs_round`), cutting long work into pieces, time base, timeout (`struct timeout`), `ms % n == 0` as a trap, longest round, NAPI (name), task (one line), [Deeper] microseconds from SysTick |
| 18-06 | state, event, transition, state machine, `switch` without `default`, table-driven, list of rules with action, `enter` as the only place that changes the state, time limit per state, waiting is a state, guard, statechart, hidden states (flags), testing all combinations, [Deeper] states inside states, entry and exit actions, history |
| 18-07 | layer, HAL, translating, bus.h (`struct bus` with `exchange` and `context`), swapping while compiling, linking or running, thermometer.h, fake-bus.h (`fails_at`), callback upwards, knowledge points down and news goes up, vendor HAL below one's own border, [Deeper] the caller brings the memory |
| 18-08 | privileged, unprivileged, thread mode, handler mode, `CONTROL`, `svc`, system call on a chip, frame (`frame[0]` to `frame[7]`), services.h, `naked`, `tst`, `ite`, MSP, PSP, `__builtin_frame_address`, PendSV, `ICSR`, [Deeper] `EXC_RETURN` values |
| 18-09 | fragmentation, static allocation, no-heap.h (`#pragma GCC poison`), `--print-memory-usage`, two questions for each array, arena, high-water mark, stack.h (`stack_paint`, `stack_never_used`), reserve of a quarter, stack at the lower end of the RAM (low.ld), `MSPLIM` (name), memory budget, `heap_1` (name) |
| 18-10 | raw value, scale, Q16.16, Q8.8, Q15, Q31, q16.h (`q16_mul`, `q16_div`, `Q16(x)`), saturation, `ssat`, filter that gets stuck, rounding against `>>`, -1 x -1 in Q15, [Deeper] sine table with straight lines, CORDIC (challenge) |
| 18-11 | remainder as a checksum, division without carries, polynomial (divisor), check value, crc16.h (`crc16`, `CRC16_START`), table with 256 and 16 entries, six parameters, reflected, CRC-32, burst, end to end (calculate early, check late), [Deeper] Hamming distance, CRC-32C |
| 18-12 | watchdog, feeding, watchdog.h (`watchdog_start`, `watchdog_feed`), NMI as a warning, alive.h (`alive_report`, `alive_all`, `alive_missing`), cause of the reset, safe mode, counting restarts, brown-out, brown-out reset, early warning, sleep modes, `SLEEPDEEP`, tickless, charge, [Deeper] independent, window and external watchdog |
| 18-13 | fault, MemManage, BusFault, UsageFault, `CFSR` and its bits, `HFSR`, `BFAR`, `MMFAR`, crash.h (`struct crash`, `crash_report`), `noipa`, victim and culprit, pointer that contains text, reading through NULL on a chip, `udf` from the compiler, IMPRECISERR, `ACTLR`, lockup, call chain from the stack |
| 18-14 | MPU, MMU (difference), region, `RBAR`, `RASR`, XN, mpu.h (`mpu_region`, `mpu_start`), `NULL` guard, stack guard, locking a part of the program in, RISC-V, `__attribute__((interrupt))` there, PMP, `ecall`, `fence`, [Deeper] subregions, C, B, S, TEX |
| 18-99 | thermostat 13: heater.h (`heater_next`, `heater_output`, `heater_update`, `heater_unlock`), six states of a burner, test of all 96 combinations against rules of what must never happen, `board_burner`, `board_flame`, `struct board_past`, `healthy`, safe mode, `EXPERIMENT`, two versions of the stored format, `%x` in print.c |
| 19-01 | job, due, response time, deadline, real-time system, hard, firm, soft, deadline from the real world, period + response time, round, worst case of a super loop, task, scheduler, RTOS, cooperative, preemptive, deadline.h (`struct deadline`, `deadline_done`), [Deeper] periodic, sporadic, aperiodic, PREEMPT_RT |
| 19-02 | context, context switch, frame, `stmdb`, `ldmia`, `mvn`, switch.h (`prepare`, `start`, `change`), tick, time slice, round robin, mini.h (`task_create`, `tasks_start`, `task_sleep`, `task_sleep_until`), idle task, starve, [Deeper] `s16` to `s31` in the context, [Expert] tickless; exercise: `ucontext_t`, `swapcontext` |
| 19-03 | FreeRTOS, LTS, kernel, port, `FreeRTOSConfig.h`, `configASSERT`, rtos.c (`rtos_failed`), build.sh, hook, `xTaskCreate`, `pdPASS`, stack in words, handle, `vTaskStartScheduler`, `vTaskDelay`, `xTaskDelayUntil`, `pdMS_TO_TICKS`, `xTaskGetTickCount`, prefixes, `BaseType_t`, `TickType_t`, running, ready, blocked, suspended, `vTaskSuspend`, `vTaskResume`, `vTaskDelete`, `eTaskGetState`, TCB, heap_1 to heap_5, Zephyr, [Deeper] `xTaskCreateStatic` |
| 19-04 | load (utilisation), rate monotonic, deadline monotonic, limit of Liu and Layland (69 percent), response time calculated in rounds (`response_of`), rounding up a division, WCET, blocking, handler as the most important task, [Deeper] earliest deadline first; exercise: Audsley's method |
| 19-05 | `xQueueCreate`, `xQueueSend`, `xQueueReceive`, `portMAX_DELAY`, `uxQueueMessagesWaiting`, length of a queue, copies or pointers, pool of buffers with the queues `empty` and `full`, gatekeeper, one queue with `kind` and union, `xQueueOverwrite`, `xQueuePeek`, mailbox, [Deeper] stream buffer, message buffer, queue set, task notification (name) |
| 19-06 | `xSemaphoreCreateMutex`, `xSemaphoreTake`, `xSemaphoreGive`, `pdTRUE`, counting semaphore, `xSemaphoreCreateCounting`, binary semaphore, priority inversion, priority inheritance, deadlock between tasks, fixed order of locks, `taskENTER_CRITICAL`, `vTaskSuspendAll` (one line), [Deeper] recursive mutex, [Expert] priority ceiling |
| 19-07 | ISR, `xSemaphoreGiveFromISR`, `xQueueSendFromISR`, `portYIELD_FROM_ISR`, `configMAX_SYSCALL_INTERRUPT_PRIORITY`, event group (`xEventGroupCreate`, `xEventGroupSetBits`, `xEventGroupWaitBits`), software timer (`xTimerCreate`, `xTimerStart`, `xTimerStop`, `xTimerReset`), timer task, task notification (`vTaskNotifyGiveFromISR`, `ulTaskNotifyTake`), choosing the right tool, [Deeper] `xTimerPendFunctionCallFromISR` |
| 19-08 | `configCHECK_FOR_STACK_OVERFLOW`, `vApplicationStackOverflowHook`, canary, `uxTaskGetStackHighWaterMark`, chain of frames with `-fstack-usage`, size = most used + 16 words + reserve, `-Wframe-larger-than`, `uxTaskGetSystemState` (name), [Deeper] wall with the MPU, `PSPLIM` (name) |
| 19-09 | bootloader and application, flash layout, boot.ld and app.ld, image with a header (`struct header`, `image_check`), pack.c (tool on the PC), the jump (`VTOR`, `msp`, `bx`), `noreturn`, what must be tidied up, restart.h (`NOTE`, `restart`), `AIRCR`, `-device loader` of QEMU, MCUboot, [Deeper] chain of loaders |
| 19-10 | A/B places, number of the product in the header, choose.h (`choose`), tries as bits in the flash, notes.h (one sector per place), confirmation, rollback, steps of a receiver, pieces with offset, recovery image, delta update, sending to few devices first, testing a power failure at every moment (cut.c), [Deeper] half-written cells |
| 19-11 | cryptographic hash, SHA-256 (sha256.h), private and public key, signature, RSA with small numbers, Ed25519, `openssl pkeyutl`, secure boot, fuses, root of trust, chain of trust, rollback protection, HMAC (one paragraph), encryption (one line), Cyber Resilience Act, [Expert] same k in ECDSA |
| 19-12 | debug port, SWD, JTAG, debug probe, GDB server, OpenOCD, attaching to a running device, watchpoints and their number, remote protocol (`$m0,4#fd`), stopping is dangerous, ring of events, logic analyser, oscilloscope, sampling rate, aliasing, trigger, [Deeper] ETM, MTB, DWT |
| 19-13 | MISRA C, rule and directive, mandatory, required, advisory, `cppcheck --addon=misra`, deviation with four answers, `--inline-suppr`, CERT C, BARR-C (names), ISO 26262, IEC 62304, DO-178C (names), [Deeper] decidable and undecidable |
| 19-99 | thermostat 14: post.h (`post_send`, `post_receive`, boxes), control.c, talk.c, saver.c, post-pc.c and post-rtos.c, main.c with `plan`, supervisor, `board_task`, mutex for the I2C bus, test-control.c |
| 20-01 | four answers (repair, pass on, stop, ignore on purpose), `MUST_USE` (`warn_unused_result`), one enum for the program, translating at the border, error with a text that grows (`error_set`, `error_add`), several labels in the opposite order, testing by letting call n fail, `/dev/full`, `tmpfile`, exponential backoff (exercise), [Deeper] sticky error, [Expert] `__attribute__((cleanup))` |
| 20-02 | clean code, guard clause, unit in the name, refactoring, comparing old and new, `clang-format` (`.clang-format`, `-i`, `--dry-run -Werror`, `clang-format off`), `.git-blame-ignore-revs`, Doxygen (`/** */`, `@brief`, `@param`, `@return`, `/**<`), `-Wdocumentation`, README, [Deeper] cyclomatic and cognitive complexity, [Expert] `SortIncludes` |
| 20-03 | attacker, vulnerability, trust boundary, five questions (how long, how large, which characters, how often, who), allow list, CWE, CVE, MITRE, CWE Top 25, SEI CERT C (rules, recommendations, 3 x 3 x 3), `clang-tidy -checks='cert-*'`, defence in depth, least privilege, constant time, salt (without the name), `getrandom`, [Deeper] attack surface, threat model, [Expert] `-fsanitize=unsigned-integer-overflow` of Clang |
| 20-04 | test double, dummy, stub, spy, fake, mock, played time, `outside.h` as a border, expected conversation (`spi_expect`, `spi_verify`), `-Wl,--wrap=time`, `__wrap_`, `__real_`, contract test, playing back a recording, CMock, Unity, CMocka, fff (names), [Deeper] weak functions as doubles, [Expert] what `--wrap` does not see |
| 20-05 | one script for all checks, `set -euo pipefail`, continuous integration, CI, workflow file, job, step, pull request, GitHub Actions, runner, hardware-in-the-loop, test bench (bench.c: `board_connect`, `board_line`, `ask`), relay, flaky test, mutation testing, CD (names), `--schedule-random`, [Deeper] `git bisect run`, [Expert] a stranger's code on your computer |
| 20-06 | profiler (counting, sampling), `valgrind --tool=callgrind`, `callgrind_annotate`, `-fno-inline`, `perf record` and `perf report` (not run), `gprof`, goal in numbers, best of many runs, Amdahl's law, speedup, ladder of improvements, moving sum, SysTick as a stopwatch, memoisation (exercise), [Deeper] profile-guided optimisation, [Expert] why times vary |
| 20-07 | map-first method, JSON, object, array, scalar, coreJSON, ECMA-404, public functions in the header, plan at the bottom of the file, conditional breakpoint and `bt` as a map, reading order in a function, Chesterton's fence, `git log -S`, starting points of firmware, call graph, [Deeper] good programs for reading, [Expert] `-fcallgraph-info` |
| 20-08 | ten tasks for a self-test, four directions, Nucleo, Raspberry Pi Pico, ESP32 (names), breadboard, resistor for an LED, open source, drafts N1570 and N3220, recursive descent (exercise), PID, CMSIS-DSP, CBMC (names) |
| 20-99 | thermostat 15: board-mock.h and board-mock.c (`board_fail`), test-keeper.c, guard.h and guard.c, `enum look`, `post_lost`, `MISSING_MAX`, `version` with `FIRMWARE_VERSION`, bench.c with a power failure (`device_off`), check.sh with a limit for the flash, mutants (exercise), FMEA (name) |
| 21-01 | requirement, R1 to R10, fridge guard: ring.c (one producer, one consumer, without a lock), samples.c, alarm.c (5 states), command.c, settings.c (two places), app.c, board.h, board-fake.c, chip.c, bench.c with the monitor of QEMU (`qom-set`), presets host, chip and experiment, known limits, `git tag` |

## Recall bank
| Chapter | Key idea | Most common wrong belief | Hook type |
|---|---|---|---|
| 01-01 | the compiler translates everything before anything runs | each printf starts a new line; "it compiles" means "it is right" | finished demo |
| 01-02 | the source file and the program are two files; edit, save, compile, run | the running program changes when you edit the source; no message from GCC means nothing happened | question |
| 01-03 | a relative path starts where you are; exit status 0 means success | `return 1` makes the program fail; `rm` uses a recycle bin | real bug |
| 01-04 | a process is a running program with its own memory; it ends when `main` returns | statements after `return` still run | finished demo |
| 01-05 | fix the first message, compile again; the mistake is there or earlier | every message is a separate mistake; warnings can wait | broken program |
| 01-06 | places are worth 1, 2, 4, 8; one hex digit is four bits | a byte goes up to 256; 0x20 is 20 | question |
| 01-07 | examples and steps first, then trace, then code | 10 m of fence with a post every 2 m needs 5 posts | real bug |
| 01-08 | C is close to the machine but portable; the standard is a document | the compiler decides what C is | true story |
| 02-01 | `=` stores a copy once; give every variable a first value | variables stay connected; new variables are 0 | finished demo |
| 02-02 | layout and comments are for people only | indentation decides what belongs together | real bug |
| 02-03 | the letter must match the value; width is a minimum | `%2f` gives two digits; numbers are cut | finished demo |
| 02-04 | `int / int` cuts; `%` is the rest; multiply first | `18 / 20 * 100` is 90 | question |
| 02-05 | one operator at a time; 0.1 is not stored exactly | `double x = 1 / 2` is 0.5; `int` rounds | question |
| 02-06 | a character is a number; `'7' - '0'` is 7 | `'7'` is 7 | question |
| 02-07 | 0 is false, everything else is true; `==` asks, `=` changes | GCC always warns about `=` | real bug |
| 02-08 | undefined means no promise at all | "it works, so it is right" | broken program |
| 03-01 | the first true condition wins; braces always | indentation decides; `else` can have a condition | demo |
| 03-02 | `&&` stops early and protects the right side | `c == 'y' \|\| 'Y'` works | question |
| 03-03 | check the result of `scanf`; it needs the place | the variable is 0 after a wrong input | demo |
| 03-04 | without `break`, the next case runs | `break` ends the `if` | real bug |
| 03-05 | start, condition, step; throw away the rest of the line | the loop stops in the middle of the body | question |
| 03-06 | last - first + 1; `< n` from 0, `<= n` from 1 | from 10 to 20 are 10 numbers | true story |
| 03-07 | iterations multiply; `break` ends one loop | `break` ends all loops | demo |
| 03-08 | what is always true at the top of the loop? | many tests prove a loop | question |
| 04-01 | a call goes there and comes back; `return` ends the function | printing and returning are the same | demo |
| 04-02 | arguments are copies | a function can change the variable of its caller | broken program |
| 04-03 | scope is where, lifetime is how long | a second `int x` in a block changes the first | question |
| 04-04 | test at the edges; one function, one job | many tests in the middle prove a lot | true story |
| 04-05 | a case that ends, and a step towards it | all calls share one set of variables | true story |
| 04-06 | choose the type by its range | `long` has 64 bits everywhere | true story |
| 04-07 | unsigned wraps, signed overflow is undefined | overflow gives an error | true story |
| 04-08 | unsigned wins; small types become `int` | `-1 < 1U` is true | broken program |
| 04-09 | first check, then convert | a cast makes it safe | real bug |
| 04-10 | brackets group, they do not fix the order | `i++ + i++` has one right answer | question |
| 04-11 | `enum` for whole numbers, `const` for the rest | a `const` can be used as a `case` label | story |
| 04-12 | `1U << n`; \|= sets, &= ~ clears | `&` binds more tightly than `==` | true story |
| 04-13 | 15 digits; each result is rounded; tolerance | rounding errors are random | true story |
| 04-14 | NaN is contagious and equal to nothing | `x == NAN` finds it | question |
| 04-15 | one variable for all calls; static starts at 0 | `static int n = 0;` is carried out each time | broken program |
| 05-01 | make it happen again, sanitizer, then GDB; go back to the cause | the line of the crash is the mistake | broken program |
| 05-02 | from 0, smaller than the size; nothing checks it | C reports a wrong index | demo |
| 05-03 | the function works on the original; hand over the length | `sizeof` works in the function | question |
| 05-04 | first row, then column; rows lie one behind the other | the number of rows is needed in the parameter | true story |
| 05-05 | `'\0'` ends a string; one byte more | `==` compares texts | question |
| 05-06 | copy with `size - 1`, always set the end mark | a comparison that gives 0 means "different" | true story |
| 06-02 (pilot) | pass an address to let a function change your variable | swapping the pointers swaps the values | broken program |
| 06-01 | `p = ...` moves the arrow, `*p = ...` changes the target | `int *p = &a` stores into `*p` | demo |
| 06-03 | `p + 1` is the next element | it is one byte further | true story |
| 06-04 | an array contains its elements, a pointer an address | "arrays are pointers" | broken program |
| 06-05 | in front of the star: the target; behind it: the pointer | `const int *p` never changes | question |
| 06-06 | to change a pointer of the caller, one star more | a grid is an `int **` | true story |
| 06-07 | name, right, left, out | read from left to right | question |
| 06-08 | without round brackets, a function is handed over | `sort(list, n, by_name())` | demo |
| 06-09 | address without a type; size in bytes | the compiler remembers the type | question |
| 06-10 | `strcmp(a, b) == 0`; `strlen` walks each time | `strncpy` is the safe `strcpy` | true story |
| 06-11 | same array: `memmove`; number in bytes | `memset(a, 1, ...)` gives ones | broken program |
| 06-12 | the result of `snprintf` is what would have been needed | `strtok` is harmless | demo |
| 06-13 | first the line, then its content | `atoi` reports errors | question |
| 06-14 | a `char` is a byte; bytes with `10` continue | `strlen` counts letters | question |
| 06-15 | wide functions count elements | `wchar_t` is the same everywhere | true story |
| 07-01 | static in data or BSS, local on the stack, malloc on the heap | the pointer lives on the heap | question |
| 07-02 | `malloc(n * sizeof *p)`, check, exactly one `free` | `free(p)` changes `p` | demo |
| 07-03 | realloc into a second variable; double, do not add | `p = realloc(p, n)` is right | broken program |
| 07-04 | each piece has one owner | no crash means no mistake | broken program |
| 07-05 | a return fetches the return address; nothing is deleted | the stack is as large as the memory | question |
| 07-06 | header in front; free memory can be scattered | `malloc(1)` costs one byte | question |
| 07-07 | read numbers from bytes with memcpy or shifts | it works on my PC, so it is right | broken program |
| 07-08 | neighbours come along for free | addresses in a program are real | demo |
| 08-01 | what belongs together goes into one type | two arrays side by side stay together | broken program |
| 08-02 | structures are copied; pointer on the left: arrow | a copy also copies what a pointer leads to | question |
| 08-03 | names in start values survive a shuffle | `typedef` creates a new type | broken program |
| 08-04 | one of several: `==`; one of many flags: `&` | flags count 1, 2, 3, 4 | demo |
| 08-05 | set label and content together | a union knows which member is valid | question |
| 08-06 | largest alignment first; size is a multiple of it | `memcmp` compares structures | numbers |
| 08-07 | not for files, networks, registers | `int x : 1` can be 1 | broken program |
| 08-08 | remember `next`, then free | `sizeof` works on an announced type | question |
| 08-09 | request `sizeof *p + n`; back with `offsetof` in bytes | `*b = *a` copies the flexible part | code to read |
| 08-10 | free blocks remember each other | sanitizers find mistakes in a pool | scenario |
| 09-01 | tokens, tree, types, improving, assembly; an error message names where the parser noticed | "it compiles, so it is right" | code to read |
| 09-02 | the program only has to behave as if; undefined behaviour is assumed never to happen | the compiler is broken if `-O2` changes the result | demo |
| 09-03 | four tools one after the other; the compiler sees one translation unit | including a `.c` file joins two files; the linker reads source text | demo |
| 09-04 | each public name has exactly one definition | the linker checks types | broken program |
| 09-05 | the loader and `_start` come before `main` | `-L` helps at the start of the program as well | question |
| 09-06 | `static inline` for tiny functions in headers | `inline` makes a function fast | code to read |
| 09-07 | `#include` copies text; declarations in `.h`, memory in `.c` | the guard prevents double definitions in two files | demo |
| 09-08 | a forward declaration is enough for pointers; each header stands alone | swapping the includes repairs a circle | broken program |
| 09-09 | external, internal, none; `extern` in the header, one definition | the same name always means the same variable | question |
| 09-10 | macros replace text: brackets round everything | a macro is a fast function | question |
| 09-11 | `#` and `##` need a second macro if the argument is to be replaced first | one step is enough | demo |
| 09-12 | the other branch is cut out before the compiler sees it | an unknown name in `#if` is an error | broken program |
| 09-13 | cut around decisions that can change | cut along the steps of the program | comparison |
| 09-14 | who needs something stands in front of who delivers it | the order of libraries does not matter | question |
| 09-15 | first the return value, then `errno`, at once | `errno` is 0 after a success | demo |
| 09-16 | open, check, use, close; the result of reading is the condition | `feof` tells whether the next reading works | demo |
| 09-17 | output waits in a buffer | the last line on the screen is the last one carried out | broken program |
| 09-18 | write a new file, check, rename | `"w"` keeps the old content until something is written | numbers |
| 09-19 | store values byte by byte, not memory; a length from outside is a claim | reading numbers needs to know the byte order of your own computer | question |
| 09-20 | the program gets finished texts; argument beats environment beats file | the program sees `*` and quotes; a program can change the variables of its shell | demo |
| 09-99 | what must survive a restart gets its own structure; reading has five results | a damaged file means: stop | true story |
| 10-01 | know what kinds of things exist, and how to look them up | the header contains the function; `abs` works for `double` | demo |
| 10-02 | `(unsigned char)` before every `ctype.h` call; skip the gaps, measure the word | the second argument of `strcspn` is a word; `isalpha` hands back 1 | question |
| 10-03 | value and place: anything used, anything left, in my range? | `strtoul` refuses `-1`; `atoi` reports errors | real bug |
| 10-04 | choose the kind of rounding by what the result is for; decide with the exact value | a cast to `int` rounds; `sin` takes degrees | question |
| 10-05 | the seed decides the whole sequence; throw left-over numbers away | `srand` belongs in front of every `rand`; `rand` is good enough for passwords | demo |
| 10-06 | negative, 0 or positive, without contradictions; `(x > y) - (x < y)` | subtracting is fine; `qsort` keeps the order of equal elements | broken program |
| 10-07 | calculate with the number, show the date | `tm_mon` 1 is January; `clock` measures waiting; every day has 24 hours | real bug |
| 10-08 | `exit` for a planned failure, `abort` for a broken program; only 8 bits arrive | cleaning up at the end always happens; the exit status can be a count | question |
| 10-09 | the user's settings for people, fixed settings for files | `strtod` always reads a point; `printf` widths count letters | demo |
| 10-10 | the function believes the caller; a format always comes from your own source code | the function can count its arguments; a `float` arrives as a `float` | broken program |
| 10-11 | clear, calculate, ask; put back what you change for the whole program | a set flag interrupts the program; `FE_INEXACT` is an error | true story |
| 10-99 | store times as numbers; hand the time over; calculate, read and print separately | the average is always typical; a test may use the time of today | true story |
| 11-01 | ask for warnings, understand them, then repair; always write `-std` | `-Wall` means all; making a warning go away solves it | demo |
| 11-02 | four families: how fast, what help, where, which settings; sanitizers in every step | `-g` makes a program slower; `-L` is for headers | question |
| 11-03 | the linker takes whole sections: small boxes and strict movers | unused functions never get into the program; `ls` shows what a program needs | true story |
| 11-04 | options turn "taken over" into "crashed"; the same `-m` options everywhere | the net replaces the check; without a library the compiler needs no functions | broken program |
| 11-05 | a rule says what is made from what; times decide | a Makefile is a list of steps from top to bottom; `make` notices changed options | scenario |
| 11-06 | one rule for all files; the compiler writes the lists of headers | a stale object file gives an error message | finished demo |
| 11-07 | CMake writes build files; configure once, build often | without a build type you get a debug build; CMake is a kind of make | true story |
| 11-08 | who needs it: only I, only my users, or both? | `PUBLIC` is the safe choice; paths begin in the main folder | broken program |
| 11-09 | make a setting known, and hand it over; see each test fail once | a CMake option is a macro; a changed start value reaches old folders | scenario |
| 11-10 | project in `CMakeLists.txt`, processor in the toolchain file; pin what you fetch | a tag always means the same files; a toolchain can be added later | finished demo |
| 11-11 | one idea in each commit; what humans have written goes in, what is built stays out | a deleted password is gone; a merge without conflict is right | scenario |
| 11-99 | layers as libraries that CMake checks; a setting in a header is `PUBLIC` | a build on my computer will work everywhere | true story |
| 12-01 | make it small first; a guess must explain everything, and predict something new | read the code until you see it; it works now, so it is repaired | true story |
| 12-02 | say when to stop, not only where; watch the data | a debugger means stepping line by line | question |
| 12-03 | follow the wrong value, and repair the cause | number 0 is the culprit; a dump fits to any build of the program | scenario |
| 12-04 | who can know it, and when: compiler, `assert` or `if` | `assert` checks the input of users; a deleted `printf` is a log | question |
| 12-05 | test both sides of each border, and the refusals; hard to test means badly divided | green tests mean no mistakes; a message is a check | question |
| 12-06 | look at what was never carried out; a fuzzer with coverage learns step by step | 100 percent means correct; chance alone is enough | true story |
| 12-07 | several tools find different things; "no message" is the state to keep | the tool says nothing, so it is right | code to read |
| 12-08 | each tool has its own task; the place of the report is not the cause | the sanitizers say nothing, so the memory is in order | riddle |
| 12-99 | large amounts, untested modes and untidy input are the gaps in tests | all tests pass, so it is right | true story |
| 13-01 | ask who decides; write assumptions down with `_Static_assert` | it works here, so it is right | puzzle with two results |
| 13-02 | undefined behaviour is information that the compiler uses everywhere | only reading one too many is harmless | code with a surprise |
| 13-03 | bytes only through `unsigned char`; compare structures member by member | equal values have equal bytes | riddle |
| 13-04 | read bytes as another type with `memcpy`, never through a cast pointer | a cast makes it right; it works with -O0 | question at the start |
| 13-05 | one header for all; `_Generic` chooses, converts nothing, calculates nothing | the same size means the same type | two files that do not fit |
| 13-06 | hole, place, cut off; the mask has the type of the number | - | true story |
| 13-07 | somebody else is looking; copy once, then calculate | volatile helps with threads; volatile makes `n++` safe | puzzle with a lost letter |
| 13-08 | `restrict` is a promise of the caller; `inline` alone creates no function | `inline` makes it fast | compare two functions |
| 13-09 | the handler only makes a note, `main` does the work | printf in a handler works | program with an experiment |
| 13-10 | changed after setjmp and needed after the jump: `volatile`; nothing is tidied up on the way | the jump turns back time | program with two results |
| 13-11 | share nothing, or all take the same lock | a right result means no race | true story |
| 13-12 | the same order of locks everywhere; the truth is in the variable, the call is only a hint | `if` is enough before cnd_wait | program that stands still |
| 13-13 | one operation on one variable; an atomic variable only once per line | no data race means no mistake | one changed word |
| 13-14 | a mutex contains everything; keep the default order | there is one common order of events | think it through, and be wrong |
| 13-15 | jump backwards is a loop; reading is for understanding, measuring for deciding | fewer instructions are faster | riddle: a division without a division |
| 13-16 | GCC only copies the text, and believes the form | the compiler checks or understands the instruction | finished demo: the name of the processor |
| 13-17 | the linker compares only names; a message with types in brackets means: `extern "C"` is missing | C++ is C with more in it | linker message |
| 13-18 | new spellings for old things; `0` is a number first, `nullptr` never | C23 breaks good C17 programs | question: which number is larger? |
| 13-19 | `const` protects, `constexpr` is known while compiling; `_BitInt` is not promoted | `auto` gives the type that I have in mind | finished demo: 50 books |
| 13-20 | attributes are notes; `unreachable` promises, `assert` checks | `[[nodiscard]]` stops the program | program without any warning that lies to the user |
| 13-21 | `ckd_...` returns true if it did NOT fit; check each step | a check by hand is good for all types | true story: Stagefright |
| 13-22 | storing is fixed, calculating is not | two's complement makes signed overflow defined | question: what does C23 say to these four? |
| 13-99 | every field can be right and the sum wrong; accepted frames must encode to the same bytes | a right checksum means a right message | true story: ping of death |
| 13-23 | at most one storage class, any number of qualifiers; each qualifier makes one promise | `static` protects against changes | true story: long on Windows |
| 14-01 | one after the other: add, inside each other: multiply; double the data and look at the factor | O(n²) is always slow | demo: ten times the data, a hundred times the work |
| 14-02 | grow by a factor; if you do not know what to take, take an array | a larger fixed step solves the problem | guess: which of three rules copies least? |
| 14-03 | inserting is O(1), finding the place is not; the arrow has no special case | lists are faster for inserting in the middle | true story: LinkedList and its author |
| 14-04 | one hook, one ring; no `NULL`, no `if` | `free` takes a thing out of its lists | a device whose tasks change lists |
| 14-05 | a promise about the order; test empty, full, and used again | a larger queue helps if the consumer is too slow | question: which brackets are in order? |
| 14-06 | each counter has one writer; first the data, then the counter | equal indexes mean empty | program that loses everything when it is full |
| 14-07 | the hash says where to look, the comparison says whether it is there; no order | equal hash means equal key | scenario: a cloakroom without numbers |
| 14-08 | the rule holds for whole subtrees; sorted input makes a list | the left child smaller and the right one larger is enough | game: guess a number with ten questions |
| 14-09 | a heap knows only the first one; sink to the smaller child | the array of a heap is sorted | question: 10,000 timers, which one is next? |
| 14-10 | look for the border between "no" and "yes"; the range must become smaller | `high = middle - 1` belongs to every binary search | true story: nine of ten programs were wrong |
| 14-11 | no method is best for all data; take qsort unless you can name a reason | qsort is stable | contest: three methods, three kinds of data |
| 14-12 | mark when found; queue for shortest ways, recursion for circles and orders | "visited twice" means a circle | true story: the bridges of Königsberg |
| 14-99 | a module can do only the arithmetic and leave the data to the caller | overwriting is always right when a ring is full | scene: the machine that stopped on Saturday |
| 15-01 | read returns how much is valid; -1 and errno; lowest free number | `write` waits its turn behind `printf` | demo: two lines change places |
| 15-02 | count what is done and ask for the rest; EINTR means again | one write arrives as one read | true story: the visitor from MIT |
| 15-03 | deleting changes the folder; a name is not the file; path = folder + name | a file without permissions cannot be deleted | riddle: the protected file that can be deleted |
| 15-04 | fork returns twice; exec does not return; collect every child | the child can change the variables of the parent | true story: chdir stopped working |
| 15-05 | read ends only when all writing ends are closed; dup2 between fork and exec | the end comes when the writer has ended | trap: the program that never finishes |
| 15-06 | signals are not counted; block, check, sigsuspend; collect in a loop | one signal per child | scene: the service that never stops in time |
| 15-07 | the return value is the error; one structure per thread | `perror` works after every function | demo: failed because of success |
| 15-08 | the size first, then the mapping; no pointers in shared memory | writing behind the end makes the file grow | demo: a file is sorted without read and write |
| 15-09 | two kinds of sockets in a server; htons; a protocol says where a message ends | one send is one read | true story: the coffee pot of Cambridge |
| 15-10 | one sendto is one recvfrom; time limit, end, longer pauses | success of sendto means it has arrived | demo: three messages to nobody |
| 15-11 | never wait except in poll; remove what has ended; a buffer for each visitor | ready means that a whole message is there | problem: a quiz with a time limit |
| 15-12 | sleep until, not for; raw mode for devices; 10 bits per byte | a serial port passes on every byte unchanged | riddle: five of seven bytes are missing |
| 15-13 | nobody checks types; one name, one structure, one version | a plugin crashes only itself | true story: Counter-Strike |
| 15-14 | nothing from the program is used unchecked; as little as possible in the kernel | every device needs a driver of one's own | idea: the coffee pot as a file |
| 15-99 | what must run must not depend on what would be nice to have | restarting always helps | true story: the cold flats of Lappeenranta |
| 16-01 | the same firmware on the PC and on the chip; only change your own bit | firmware needs `printf` to show that it runs | question: how many computers are in your home? |
| 16-02 | clock first, then set up, then use; count minus one | a register that reads 0 means a broken chip | true story: seven chips become four |
| 16-03 | empty the field, then put in; read once, write once; check whether it fits | reserved bits can be ignored | puzzle: what does 0x01382037 mean? |
| 16-04 | delete the flag first; `=` with w1c; SET without reading | a test without an error proves that there is no race | bug: the motor that does not stop |
| 16-05 | fill the gaps, check the last member; no bit-fields for registers | bit-fields change only one bit | question: 25 lines for five ports? |
| 16-06 | an input must never float; hide active low in one function | an unconnected pin reads 0 | riddle: the lamp that feels your hand |
| 16-07 | `const` saves RAM; keep the ELF file; `-lgcc` | without a library, nothing is linked at all | question: why can one not start this file? |
| 16-08 | two words at the beginning; copy, clear, then main; no global variables before that | the compiler gives variables their starting value | riddle: 42 becomes 2779096485 |
| 16-09 | .data runs in RAM and is stored in flash; & before names from the script | an unused vector table is kept automatically | riddle: a variable that is defined nowhere |
| 16-10 | bytes from outside: put together with shifts; `section` and `noinline` together; `used` for the compiler, `KEEP` for the linker | if an unaligned read works once, it is right on this chip | bug: works with -Os, crashes with -O0 |
| 16-11 | the library formats, you connect `_write`, `_read`, `_sbrk`; end debug messages with a new line; no semihosting in the finished device | without `malloc` in the program, no heap is needed | demo: one `printf`, seven missing functions |
| 16-12 | erase, write, check; a BIN file has no address; keep each ELF file | writing to flash replaces the old value | puzzle: 476 bytes become half a gigabyte |
| 16-13 | note it, and go; delete the flag first, then work; values that belong together: lock, copy, unlock | a volatile flag counts events | question with numbers: ten presses, three seen |
| 16-99 | a library that only calculates runs everywhere; one header is the border to the device | a program for a chip can only be tested on the chip | true story: Voyager 1 and the lost memory chip |
| 17-01 | clock, level, mode; all accesses through two functions, and the PC can play the chip | a test on the PC is worth nothing without the chip | broken lines: the lamp that stays dark |
| 17-02 | believe a new level only after 20 ms of quiet; once needs an event, as long as needs a state | an interrupt is best for a button | true story with numbers: the red button |
| 17-03 | clock / prescaler / (reload + 1); smallest prescaler that fits; the handler deletes the flag first | an interrupt needs only one permission | true story: 18.2 ticks per second |
| 17-04 | the timer notes the time itself; differences in the width of the timer; no edge means no new value | an encoder must be debounced | numbers: 1007.5 in place of 1000 |
| 17-05 | steps = clock / frequency; compare goes from 0 to reload + 1; begin with 0 | PWM needs the program at every pulse | true story: an amplifier ahead of its time |
| 17-06 | two registers are two moments: read the time again; a number in a backup register says that the clock was set | locking the interrupts also stops the clock | true story: a watch for the price of a car |
| 17-07 | the reference is the ruler; more than twice as fast as the fastest vibration; average for noise, median for spikes | more bits are always more exact | true story: a CD number from a television picture |
| 17-08 | look in the middle, begin anew at each start bit; at most 2 percent per side | nonsense on the terminal means a broken cable | puzzle: Hello becomes FC FD FD FD FD |
| 17-09 | the handler fetches, main works; size = bytes per second x longest pause | the interrupt sends the first byte by itself | true story: the queue that did not work |
| 17-10 | every sending is a receiving; CS marks a message; ask for the ID first | a missing slave is noticed | finished demo: twelve buttons over three wires |
| 17-11 | everybody only pulls down or lets go; look at whether SCL is really high; 9 beats free the bus | restarting the chip frees a blocked bus | question: how does the PC know the size of the monitor? |
| 17-12 | 0 wins, so the smallest ID wins without lost time; counter and time limit in the program | CAN knows who has sent a frame | scene: two people begin to speak at the same moment |
| 17-13 | work on the half that is left alone; buffer static, width right, flag volatile | DMA notices when the buffer is full | question with numbers: 48,000 values per second |
| 17-14 | never destroy the old one before the new one is complete; the best write is none at all | reading wears out the flash, or: it lasts for ever | true story with numbers: the worn-out screen computers |
| 17-15 | who gives the beat, and how does one learn what is there; check every length | a mouse reports by itself | question: how many ways does a phone have to talk? |
| 17-99 | extend a library by adding; for each part: limit, message, safe side | a sensor always answers | true story: the caretaker who came every hour |
| 18-01 | the smaller number wins; pending is a note, not a counter; levels belong to the top bits | a high number is a high priority | broken program: the emergency stop that waits |
| 18-02 | the worst case counts, and your handler is part of the latency of all others; hardware is punctual, programs are ready in time | the fast average is what matters | question with numbers: which device cuts better? |
| 18-03 | `volatile` guarantees accesses, not indivisible steps; test with an interrupt at every place | `volatile` makes `n++` safe | true story: the silent alarm of Ohio |
| 18-04 | `volatile` keeps the order only among volatile accesses; who has the newer data decides between clean and invalidate | one address has one value | riddle: the display shows the old value |
| 18-05 | cost per look, per event, per block; no function in the loop waits | an interrupt is always better than polling | true story with a calculation: more packets, less work |
| 18-06 | several flags are hidden states; every place of the table must be filled in; waiting means that a state is missing | flags are simpler than states | code with a surprise: the same button, two answers |
| 18-07 | calls go down, news goes up, each layer translates; a fake shares your mistakes about the manual | the more layers, the better | finished demo: three thermometers, one driver |
| 18-08 | the core protects its registers only if the code has given up its privileges; a service must check everything | layers in the source protect while running | question with an experiment: a pointer stops the clock |
| 18-09 | how many at most, and what with one more; calculate and measure the stack | free memory is usable memory | true story with two numbers: 41 or 94 percent |
| 18-10 | divide after multiplying, multiply before dividing, 64 bits for the product; more bits inside than at the output | fixed point is less exact than float | riddle: 384 times 576 is 864 |
| 18-11 | a CRC is the remainder of a division; without the check value you know nothing; calculate early, check late | a CRC protects from attackers | broken program: 19 becomes 91 |
| 18-12 | feed at one place when all have reported success; a reset is a chance, not a cure; do not wake up for nothing | a watchdog in the timer interrupt protects | true story: Clementine and the thruster |
| 18-13 | `pc` shows the victim, not always the culprit; keep the ELF file of every version; note and restart | a HardFault says nothing | puzzle: five numbers from a customer |
| 18-14 | a forbidden access is stopped before it happens, so `pc` shows the culprit; on RISC-V the core saves no registers | the MPU also checks the DMA | experiment: three mistakes without a word |
| 18-99 | write down what must never happen, and test all combinations; ask whether one safety net cancels out another | a single `bool` is enough for a heating | question: what happens at three o'clock when the flame goes out? |
| 19-01 | a result must be right and in time; response = all others once + itself; the watch starts when the job is due; tasks do not create time | real time means fast | true story: the camera that shows the right picture after 11 seconds |
| 19-02 | a waiting task is one number, its stack pointer; PendSV exchanges PSP; every task must sleep through the scheduler | an important task may wait in a loop | finished demo: two endless loops, both have counted |
| 19-03 | you know everything behind the names; a parameter must live as long as the task; larger number wins | a stack size is in bytes | table: your scheduler and FreeRTOS side by side |
| 19-04 | a priority is a tool, not a medal; begin with a guess and repeat until R stays the same; a measurement is a lower limit | the most important task gets the highest priority | riddle: the same device fails or works, depending on two numbers |
| 19-05 | a queue copies, and waiting at it costs nothing; a buffer has one owner; no length helps if the receiver is slower on average | a longer queue makes a slow receiver faster | broken program: time and value do not belong together |
| 19-06 | mutex: who may use it? semaphore: has something happened? inheritance limits the waiting; a fixed order prevents the circle | a binary semaphore is as good as a mutex | true story: Pathfinder on Mars |
| 19-07 | only interrupts with a number of 64 or more may call FreeRTOS, and 0 is the value after a reset; all timers share one task | the ending FromISR alone makes a call safe | table: the events of one second |
| 19-08 | a stack that is too small damages the neighbour; a mark shows only what has happened, so add 16 words | the task with the small stack is the one that crashes | riddle: 215 becomes 589505315 |
| 19-09 | check magic, size, CRC in this order; VTOR, stack, jump; a note in the RAM over a restart | jumping to the application is enough | finished demo: two programs in one flash |
| 19-10 | never write over what is still needed; the most important mark comes last; confirm only when the next update can be received | a right CRC means that the firmware fits | true story: the locks of LockState |
| 19-11 | a CRC is against accidents, a signature against people; everybody checks, one signs; a signature never expires | a right CRC proves who made it | broken program: the forged image with a right CRC |
| 19-12 | follow the signal from the peripheral to the code; the debugger stops the core, not the world; too few samples give a wrong picture without a word | stopping the core stops the device | a device that hangs, found with nine commands |
| 19-13 | less language, fewer mistakes; break a rule properly, with a reason; each change can bring in a new mistake | a program that follows all rules has no mistakes | broken program: 50 km/h backwards |
| 19-99 | divide by deadlines and by "may it wait?"; each piece of data has one owner; the control waits for no answer | one task per function | three wishes that would stop the loop |
| 20-01 | a log line is not an answer; each function adds what it knows, one prints; let call 1 fail, then call 2 | an error that was written into the log has been handled | true story: a TODO and 4,000 computers |
| 20-02 | clean means that somebody else can change it safely; record today's behaviour, then small steps; comments say why | more comments make code cleaner | puzzle: what does calc calculate? |
| 20-03 | check everything once, at the border; allow, do not forbid; a length from outside is a claim | nobody will ever type this | broken program: ten letters make a technician |
| 20-04 | time is an input like all others; the result for a fake, the conversation for a mock; a fake contains your misunderstandings | if all tests with the fake pass, the device works | demo: a year in the life of a refrigerator in one second |
| 20-05 | one command, one exit status; a fresh computer gets only what was committed; test the alarm | a flaky test is bad luck | broken demo: the forgotten header at Ben's |
| 20-06 | measure first, one change at a time, stop when the goal is reached; what you do not improve sets the limit | one can see where a program is slow | riddle: which of four functions is slow? |
| 20-07 | a question first, then from far to near: outside, run, map, one path, one function, experiment | one reads a program from line 1 | a task until noon: why is .5 rejected? |
| 20-08 | recognising is not doing: write from an empty file with a clock; small and finished; think first, then look it up | whoever has read the book can program | the first program once more, with other questions |
| 20-99 | let every access fail once; nothing there and I cannot see it are two answers; test also that the alarm does not come | all tests are green, so it is finished | a real mistake of thermostats 12 to 14 |
| 21-01 | requirements with numbers and a test for each; the same library on the PC and on the chip; deliver what was checked | finished means without mistakes | true story: the silent alarm of a freezer |

## Saved quiz questions
From the pilot's old warm-up. Put each in the end quiz of its chapter, then delete it here.

None are left. (The one for 06-01 was used on 2026-12-30.)

## Outline
Status: todo, writing (last finished section), written, tested, reviewed.
"Note" lines are teaching-order rules copied from SPEC.md.

### Part 1: Start
- 01-01-your-first-program | Your first program | reviewed
  - Note: Get one program running within minutes (offer an optional online compiler), then local setup in 01-02. History, standards and compiler comparison wait until 01-08.
- 01-02-set-up-your-computer | Set up your computer | reviewed
- 01-03-the-terminal | The terminal | reviewed
- 01-04-how-computers-run-programs | How computers run programs | reviewed
- 01-05-reading-error-messages | Reading error messages | reviewed
- 01-06-binary-and-hex | Binary and hex | reviewed
- 01-07-how-to-think-through-a-problem | How to think through a problem | reviewed
- 01-08-the-story-of-c | The story of C | reviewed
- 01-99 Part 1 wrap-up - reviewed
  - Project: plan and write a small "about me" card program

### Part 2: Basics (first pass)
- 02-01-variables-and-int | Variables and int | reviewed
  - Note: Parts 2-4 run in two passes. Pass 1 covers int, double, char, printf, arithmetic, comparison, if, loops and simple functions. Before `if`, use fixed values, not input.
- 02-02-comments-names-and-layout | Comments, names and layout | reviewed
- 02-03-printing-with-printf | Printing with printf | reviewed
- 02-04-arithmetic | Arithmetic | reviewed
- 02-05-numbers-with-a-decimal-point | Numbers with a decimal point | reviewed
- 02-06-characters | Characters | reviewed
- 02-07-true-false-and-comparing | True, false and comparing | reviewed
- 02-08-when-c-makes-no-promise | When C makes no promise | reviewed
  - Note: Introduce undefined behaviour early; full detail is in 13-02.
- 02-99 Part 2 wrap-up - reviewed
  - Project: unit converter with fixed values

### Part 3: Control flow
- 03-01-making-decisions-with-if | Making decisions with if | reviewed
- 03-02-combining-conditions | Combining conditions | reviewed
- 03-03-reading-input-with-scanf | Reading input with scanf | reviewed
  - Note: Teach checked scanf with `if`; fgets + strtol wait until after pointers (06-13).
- 03-04-choosing-with-switch | Choosing with switch | reviewed
- 03-05-repeating-with-while | Repeating with while | reviewed
- 03-06-counting-with-for | Counting with for | reviewed
- 03-07-nested-loops-break-continue | Nested loops, break and continue | reviewed
- 03-08-loops-you-can-trust | Loops you can trust | reviewed
- 03-99 Part 3 wrap-up - reviewed
  - Project: thermostat v1: menu loop

### Part 4: Functions, then basics (second pass)
- 04-01-writing-functions | Writing functions | reviewed
- 04-02-prototypes-and-copies | Prototypes and copies | reviewed
- 04-03-scope-and-lifetime | Scope and lifetime | reviewed
- 04-04-small-functions-and-assert | Small functions and assert | reviewed
- 04-05-recursion | Recursion | reviewed
- 04-06-integer-types-and-limits | Integer types and limits | reviewed
  - Note: Pass 2 starts here, after functions: limits, representation, conversions, evaluation order, bitwise, floating-point detail, storage durations.
- 04-07-how-integers-are-stored | How integers are stored | reviewed
- 04-08-integer-conversions | Integer conversions | reviewed
  - Note: From here on, also show -Wconversion and -Wshadow.
- 04-09-safe-conversions | Safe conversions | reviewed
- 04-10-order-in-expressions | Order in expressions | reviewed
- 04-11-values-and-constants | Values and constants | reviewed
- 04-12-bitwise-basics | Bitwise basics | reviewed
- 04-13-how-floating-point-works | How floating point works | reviewed
- 04-14-strange-floating-point-values | Strange floating point values | reviewed
- 04-15-storage-durations | Storage durations | reviewed
  - Note: First look at linkage only; teach it in full with multiple files (09-09).
- 04-99 Part 4 wrap-up - reviewed
  - Project: thermostat v2: split into functions, tested with assert

### Part 5: Arrays and strings
- 05-01-find-your-crash | Find your crash | reviewed
  - Note: Before arrays, give a short "find your crash" recipe: -g, sanitizers, GDB basics.
- 05-02-arrays | Arrays | reviewed
- 05-03-arrays-and-functions | Arrays and functions | reviewed
- 05-04-grids | Grids | reviewed
- 05-05-strings | Strings | reviewed
  - Note: Order: array and string basics, then pointers, then string and memory functions (06-10 on).
- 05-06-strings-by-hand | Strings by hand | reviewed
- 05-99 Part 5 wrap-up - reviewed
  - Project: thermostat v3: reading history

### Part 6: Pointers, then text
- 06-01-addresses-and-pointers | Addresses and pointers | reviewed
- 06-02-the-swap-example | The swap example | reviewed
  - Note: Made from the pilot of step 3b, with a new challenge, a tip and a fun box.
- 06-03-pointer-arithmetic | Pointer arithmetic | reviewed
- 06-04-arrays-versus-pointers | Arrays versus pointers | reviewed
- 06-05-const-correctness | Const correctness | reviewed
- 06-06-pointers-to-pointers | Pointers to pointers | reviewed
- 06-07-reading-declarations | Reading declarations | reviewed
- 06-08-function-pointers | Function pointers | reviewed
- 06-09-void-pointers | Void pointers | reviewed
- 06-10-string-functions | String functions | reviewed
- 06-11-memory-functions | Memory functions | reviewed
- 06-12-building-and-splitting-strings | Building and splitting strings | reviewed
- 06-13-safe-input | Safe input | reviewed
  - Note: fgets + strtol come after pointers. Only a first look at errno.
- 06-14-unicode-and-utf-8 | Unicode and UTF-8 | reviewed
- 06-15-wide-characters | Wide characters | reviewed
- 06-99 Part 6 wrap-up - reviewed
  - Project: word counter (stand-alone tool)

### Part 7: Memory
- 07-01-how-memory-behaves | How memory behaves | reviewed
- 07-02-dynamic-memory | Dynamic memory | reviewed
- 07-03-growing-memory-safely | Growing memory safely | reviewed
- 07-04-ownership-and-memory-bugs | Ownership and memory bugs | reviewed
- 07-05-the-stack-up-close | The stack up close | reviewed
- 07-06-how-a-heap-works | How a heap works | reviewed
- 07-07-alignment | Alignment | reviewed
- 07-08-virtual-memory-and-cache | Virtual memory and cache | reviewed
- 07-99 Part 7 wrap-up - reviewed
  - Project: hex dump of memory (stand-alone tool)

### Part 8: Custom types
- 08-01-structs | Structs | reviewed
- 08-02-structs-in-functions | Structs in functions | reviewed
- 08-03-clean-initialising-and-names | Clean initialising and names | reviewed
- 08-04-enums-and-flags | Enums and flags | reviewed
- 08-05-unions | Unions | reviewed
- 08-06-struct-layout | Struct layout | reviewed
- 08-07-bit-fields | Bit fields | reviewed
- 08-08-hiding-the-details | Hiding the details | reviewed
- 08-09-flexible-members-and-container-of | Flexible members and container of | reviewed
- 08-10-memory-pools | Memory pools | reviewed
  - Note: Structs come before memory pools.
- 08-99 Part 8 wrap-up - reviewed
  - Project: thermostat v4: structs and enums

### Part 9: Larger programs and how they are built
- 09-01-how-a-compiler-works | How a compiler works | reviewed
- 09-02-what-the-optimiser-may-do | What the optimiser may do | reviewed
- 09-03-how-the-build-works | How the build works | reviewed
- 09-04-symbols-and-linking | Symbols and linking | reviewed
- 09-05-loading-a-program | Loading a program | reviewed
- 09-06-inline-functions | Inline functions | reviewed
  - Note: inline basics come before headers.
- 09-07-header-files | Header files | reviewed
- 09-08-headers-in-bigger-programs | Headers in bigger programs | reviewed
- 09-09-sharing-names-between-files | Sharing names between files | reviewed
  - Note: Teach full linkage together with multiple files.
- 09-10-macros | Macros | reviewed
- 09-11-clever-macros | Clever macros | reviewed
- 09-12-conditional-compilation | Conditional compilation | reviewed
- 09-13-designing-modules | Designing modules | reviewed
- 09-14-making-libraries | Making libraries | reviewed
- 09-15-errno-and-reporting-errors | Errno and reporting errors | reviewed
  - Note: Teach errno before files.
- 09-16-reading-and-writing-files | Reading and writing files | reviewed
- 09-17-buffering | Buffering | reviewed
- 09-18-binary-files-and-positions | Binary files and positions | reviewed
- 09-19-saving-data-that-travels | Saving data that travels | reviewed
- 09-20-arguments-and-environment | Arguments and environment | reviewed
- 09-99 Part 9 wrap-up - reviewed
  - Project: thermostat v5: several files with saved settings

### Part 10: Standard library tour
- 10-01-map-of-the-library | Map of the library | reviewed
- 10-02-testing-characters-and-text | Testing characters and text | reviewed
- 10-03-numbers-from-text | Numbers from text | reviewed
- 10-04-math | Math | reviewed
- 10-05-random-numbers | Random numbers | reviewed
- 10-06-sorting-and-searching-with-the-library | Sorting and searching with the library | reviewed
- 10-07-time | Time | reviewed
- 10-08-ending-a-program | Ending a program | reviewed
- 10-09-locale-and-wide-text | Locale and wide text | reviewed
- 10-10-variadic-functions | Variadic functions | reviewed
- 10-11-rare-numeric-headers | Rare numeric headers | reviewed
- 10-99 Part 10 wrap-up - reviewed
  - Project: thermostat v6: timestamps and a statistics report

### Part 11: Build tools
- 11-01-gcc-stages-and-warnings | GCC stages and warnings | reviewed
- 11-02-gcc-for-everyday-work | GCC for everyday work | reviewed
- 11-03-gcc-linking-and-size | GCC linking and size | reviewed
- 11-04-gcc-security-and-target-flags | GCC security and target flags | reviewed
- 11-05-make-basics | Make basics | reviewed
- 11-06-make-for-real-projects | Make for real projects | reviewed
- 11-07-cmake-first-steps | CMake first steps | reviewed
- 11-08-cmake-libraries-and-folders | CMake libraries and folders | reviewed
- 11-09-cmake-options-tests-presets | CMake options, tests and presets | reviewed
- 11-10-cmake-beyond-your-computer | CMake beyond your computer | reviewed
- 11-11-git-basics | Git basics | reviewed
- 11-99 Part 11 wrap-up - reviewed
  - Project: thermostat v7: built with CMake

### Part 12: Debugging, testing and analysis
- 12-01-a-debugging-method | A debugging method | reviewed
- 12-02-gdb-in-depth | GDB in depth | reviewed
- 12-03-after-the-crash | After the crash | reviewed
- 12-04-assertions-and-logging | Assertions and logging | reviewed
- 12-05-unit-testing | Unit testing | reviewed
- 12-06-coverage-and-fuzzing | Coverage and fuzzing | reviewed
- 12-07-static-analysis | Static analysis | reviewed
- 12-08-dynamic-analysis | Dynamic analysis | reviewed
- 12-99 Part 12 wrap-up - reviewed
  - Project: thermostat v8: unit tests, logging and a planted-bug hunt

### Part 13: Advanced C
- 13-01-portability | Portability | reviewed
- 13-02-undefined-behaviour-in-depth | Undefined behaviour in depth | reviewed
- 13-03-bytes-behind-the-values | Bytes behind the values | reviewed
- 13-04-strict-aliasing | Strict aliasing | reviewed
- 13-05-compatible-types-and-generic | Compatible types and _Generic | reviewed
- 13-06-advanced-bitwise-work | Advanced bitwise work | reviewed
- 13-07-volatile | Volatile | reviewed
- 13-08-restrict-and-inline-rules | Restrict and inline rules | reviewed
- 13-09-signals | Signals | reviewed
- 13-10-long-jumps | Long jumps | reviewed
- 13-11-threads | Threads | reviewed
- 13-12-threads-working-together | Threads working together | reviewed
- 13-13-atomics | Atomics | reviewed
- 13-14-memory-ordering | Memory ordering | reviewed
- 13-15-reading-assembly | Reading assembly | reviewed
- 13-16-inline-assembly | Inline assembly | reviewed
- 13-17-c-and-cpp-together | C and C++ together | reviewed
- 13-18-c23-new-keywords | C23 new keywords | reviewed
  - Note: C23 chapters: state the minimum GCC or library version per feature and test it with a probe.
- 13-19-c23-types | C23 types | reviewed
- 13-20-c23-attributes-and-preprocessor | C23 attributes and preprocessor | reviewed
- 13-21-c23-library | C23 library | reviewed
- 13-22-c23-changed-rules | C23 changed rules | reviewed
- 13-23-all-types-and-specifiers | All types and specifiers | reviewed
- 13-99 Part 13 wrap-up - reviewed
  - Project: bit-field packer and safe message decoder (stand-alone tool)

### Part 14: Data structures
- 14-01-counting-the-work | Counting the work | reviewed
- 14-02-dynamic-array | Dynamic array | reviewed
- 14-03-linked-list | Linked list | reviewed
- 14-04-doubly-linked-and-intrusive-lists | Doubly linked and intrusive lists | reviewed
- 14-05-stacks-and-queues | Stacks and queues | reviewed
- 14-06-ring-buffer | Ring buffer | reviewed
- 14-07-hash-table | Hash table | reviewed
- 14-08-trees | Trees | reviewed
- 14-09-balanced-trees-and-heaps | Balanced trees and heaps | reviewed
- 14-10-searching | Searching | reviewed
- 14-11-sorting | Sorting | reviewed
- 14-12-graphs | Graphs | reviewed
- 14-99 Part 14 wrap-up - reviewed
  - Project: thermostat v9: ring buffer

### Part 15: System programming basics (Linux)
- 15-01-system-calls-and-file-descriptors | System calls and file descriptors | reviewed
- 15-02-when-reads-come-up-short | When reads come up short | reviewed
- 15-03-files-and-folders-on-linux | Files and folders on Linux | reviewed
- 15-04-processes | Processes | reviewed
- 15-05-pipes | Pipes | reviewed
- 15-06-handling-signals-properly | Handling signals properly | reviewed
- 15-07-pthreads | pthreads | reviewed
- 15-08-mapping-and-sharing-memory | Mapping and sharing memory | reviewed
- 15-09-tcp-sockets | TCP sockets | reviewed
- 15-10-udp-sockets | UDP sockets | reviewed
- 15-11-waiting-for-many-things | Waiting for many things | reviewed
- 15-12-clocks-and-serial-ports | Clocks and serial ports | reviewed
- 15-13-ioctl-and-plugins | ioctl and plugins | reviewed
- 15-14-inside-the-kernel | Inside the kernel | reviewed
- 15-99 Part 15 wrap-up - reviewed
  - Project: thermostat v10: read over a socket

### Part 16: Embedded foundations
- 16-01-blink-a-simulated-led | Blink a simulated LED | reviewed
  - Note: Start Part 16 by blinking a simulated LED through a register; startup code and linker scripts follow in 16-08 and 16-09. Confirm the QEMU board (such as mps2-an385) works before writing this chapter.
- 16-02-inside-a-microcontroller | Inside a microcontroller | reviewed
- 16-03-registers-and-bit-masks | Registers and bit masks | reviewed
- 16-04-register-hazards | Register hazards | reviewed
- 16-05-register-structs-and-vendor-headers | Register structs and vendor headers | reviewed
- 16-06-datasheets-and-pins | Datasheets and pins | reviewed
- 16-07-cross-compiling | Cross compiling | reviewed
- 16-08-startup-code | Startup code | reviewed
- 16-09-linker-scripts | Linker scripts | reviewed
- 16-10-attributes-and-placement | Attributes and placement | reviewed
- 16-11-a-small-c-library | A small C library | reviewed
- 16-12-images-and-flashing | Images and flashing | reviewed
- 16-13-interrupt-basics | Interrupt basics | reviewed
  - Note: Teach interrupt basics before timers (17-03) and DMA (17-13).
- 16-99 Part 16 wrap-up - reviewed
  - Project: thermostat v11: registers, running in QEMU

### Part 17: Embedded peripherals
- 17-01-gpio | GPIO | reviewed
- 17-02-button-debounce | Button debounce | reviewed
- 17-03-timers | Timers | reviewed
- 17-04-input-capture-and-encoders | Input capture and encoders | reviewed
- 17-05-pwm | PWM | reviewed
- 17-06-real-time-clock | Real-time clock | reviewed
- 17-07-adc-and-dac | ADC and DAC | reviewed
- 17-08-uart | UART | reviewed
- 17-09-uart-with-interrupts | UART with interrupts | reviewed
- 17-10-spi | SPI | reviewed
- 17-11-i2c | I2C | reviewed
- 17-12-can | CAN | reviewed
- 17-13-dma | DMA | reviewed
- 17-14-flash-and-eeprom | Flash and EEPROM | reviewed
- 17-15-other-buses | Other buses | reviewed
- 17-99 Part 17 wrap-up - reviewed
  - Project: thermostat v12: simulated sensor and UART drivers

### Part 18: Embedded software design
- 18-01-the-interrupt-controller | The interrupt controller | reviewed
- 18-02-fast-and-safe-handlers | Fast and safe handlers | reviewed
- 18-03-sharing-data-with-interrupts | Sharing data with interrupts | reviewed
- 18-04-barriers-dma-and-cache | Barriers, DMA and cache | reviewed
- 18-05-polling-interrupts-or-dma | Polling, interrupts or DMA? | reviewed
- 18-06-state-machines | State machines | reviewed
- 18-07-driver-layers | Driver layers | reviewed
- 18-08-privilege-and-two-stacks | Privilege and two stacks | reviewed
- 18-09-memory-without-malloc | Memory without malloc | reviewed
- 18-10-fixed-point | Fixed point | reviewed
- 18-11-crc | CRC | reviewed
- 18-12-staying-alive | Staying alive | reviewed
- 18-13-decoding-a-hardfault | Decoding a HardFault | reviewed
- 18-14-mpu-and-risc-v | MPU and RISC-V | reviewed
- 18-99 Part 18 wrap-up - reviewed
  - Project: thermostat v13: state machine

### Part 19: RTOS and production firmware
- 19-01-what-real-time-means | What real time means | reviewed
- 19-02-build-a-tiny-scheduler | Build a tiny scheduler | reviewed
- 19-03-first-freertos-program | First FreeRTOS program | reviewed
- 19-04-will-it-meet-its-deadline | Will it meet its deadline? | reviewed
- 19-05-queues | Queues | reviewed
- 19-06-locks-and-priority-inversion | Locks and priority inversion | reviewed
- 19-07-events-timers-and-isr-safe-calls | Events, timers and ISR-safe calls | reviewed
- 19-08-watching-task-stacks | Watching task stacks | reviewed
- 19-09-bootloader | Bootloader | reviewed
- 19-10-firmware-update | Firmware update | reviewed
- 19-11-trusted-firmware | Trusted firmware | reviewed
- 19-12-hardware-debugging | Hardware debugging | reviewed
- 19-13-misra-c | MISRA C | reviewed
- 19-99 Part 19 wrap-up - reviewed
  - Project: thermostat v14: FreeRTOS tasks

### Part 20: Good practice
- 20-01-error-handling | Error handling | reviewed
- 20-02-clean-code-and-documentation | Clean code and documentation | reviewed
- 20-03-secure-code | Secure code | reviewed
- 20-04-mocking-hardware | Mocking hardware | reviewed
- 20-05-automatic-testing | Automatic testing | reviewed
- 20-06-profiling-and-optimising | Profiling and optimising | reviewed
- 20-07-reading-other-peoples-code | Reading other people's code | reviewed
- 20-08-what-to-learn-next | What to learn next | reviewed
- 20-99 Part 20 wrap-up - reviewed
  - Project: thermostat v15: reviewed, mocked and checked in CI

### Final project
- 21-01-the-finished-device | The finished device | reviewed

### Appendices
- 90-01-glossary | Glossary | reviewed
- 90-02-precedence | Precedence | reviewed
- 90-03-printf-and-scanf-formats | Printf and scanf formats | reviewed
- 90-04-library-reference | Library reference | reviewed
- 90-05-common-errors | Common errors | reviewed
- 90-06-gcc-flags | GCC flags | reviewed
- 90-07-cmake-cheat-sheet | CMake cheat sheet | reviewed
- 90-08-gdb-cheat-sheet | GDB cheat sheet | reviewed
- 90-09-bit-tricks | Bit tricks | reviewed
