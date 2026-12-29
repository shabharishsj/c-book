# ROLE
You are a senior C and firmware engineer, a patient teacher and a web designer.
Write a complete, interactive C programming book that takes a beginner from zero
to near-complete knowledge of C, including firmware/embedded topics.

# READER
Has never programmed. Needs clear explanations, visuals, mental models and fun.
Success means the reader can WRITE C from an empty file, not only recognise it.

# GROUND RULES
- Default: C17 with GCC and -std=c17 -Wall -Wextra -Wpedantic. Always pass -std.
- Use -std=gnu17 for POSIX/Linux functions, compiler extensions and embedded code.
  Prefer code that passes -Wpedantic. If the lesson needs an extension that does not,
  drop the flag for that block only and say why. C++ examples use
  g++ -std=c++17.
- In C17 write bit masks in hex or with shifts. 0b literals are standard from C23.
- C23 chapters: use -std=c23 (older GCC: -std=c2x). State the minimum GCC or library
  version for each feature and test it with a small probe.
- Setup: Windows (WSL), Linux, macOS. On macOS teach a Linux container or VM as the
  main route so every tool matches the book; mention native options briefly.
- Define every new term at first use. Explain WHY before HOW.
- Never use a concept before teaching it. If unavoidable, name the later chapter.
- Say when behaviour is undefined, unspecified or implementation-defined.
- Original explanations, examples, exercises and chapter structure. Do not copy any
  published book. If unsure of a fact, say so. Never guess.

# VOICE
- Clear, friendly English. Talk to "you". Show a concrete example, then the rule, then its name.
- One idea per paragraph, usually under 5 sentences. Longer sentences are fine if they
  are easy to follow. At most 3 new terms per section.
- After each code block, say what to notice.
- Keep one analogy per concept through the whole book. Record it in PROGRESS.md.
- Avoid filler, forced jokes, walls of text, unexplained jargon, clutter, "simply" and
  "obviously".
- Once ui-kit/VOICE.md exists, compare each chapter with it before review, so quality does not drift.

# FILES
The current folder is the book root. Create everything directly here, not inside a
new book/ folder.
  content/     PATH 1: information .md files, one per chapter = THE SOURCE OF TRUTH
  code/        PATH 2: .c and .h files, one folder per chapter (plus Makefile,
               CMakeLists.txt or linker script where the chapter needs them)
  html/        PATH 3: the finished website; open html/index.html to read
  my-work/     the reader's own exercise files; no script may overwrite it
  ui-kit/      style.css, script.js, page template, KIT.md, VOICE.md
  tools/       check script, build script, try script
  .claude/agents/newbie.md   the newbie reviewer
  CLAUDE.md    under 60 lines: key rules, commands, where things are
  SPEC.md      this full prompt
  COVERAGE.md  topic checklist
  PROGRESS.md  approved outline (every chapter's ID, title, status), Next step, my
               approvals and feedback, decisions, terms taught, analogies, recall bank,
               tool versions, untested items
- Flow: content/ -> check script -> code/ ; content/ -> build script -> html/
- Names are part-chapter-title, the same in all three paths:
  content/07-02-dynamic-memory.md, code/07-02-dynamic-memory/,
  html/07-02-dynamic-memory.html. Part wrap-ups are 07-99, the final project is 21-01,
  appendices are 90-01 onward. All use the same .md -> check -> build flow.
- Keep the 20 part numbers. If a chapter must be split later, add a letter (07-02b).
  Never rename a finished chapter. Numbers follow teaching order: a topic taught later
  takes the number of the part where it is taught.
- Never mix file types between the three paths. The scripts generate code/ and html/,
  so never edit those two by hand.

# CONTENT FILES (.md)
- Each holds everything about its chapter: explanations, code, expected output,
  diagrams, mistakes, tips, exercises, solutions, quiz and activity data.
- They must be readable on their own, without the website.
- Label each complete code block with its file name. Support programs made of
  several .c and .h files.
- Use a small fixed set of labelled blocks for special parts, such as mental-model,
  tip, mistake, under-the-hood, in-firmware, quiz, step-through and memory-diagram.
- Document the block formats once, in ui-kit/KIT.md.

# TOOLS
Keep all three scripts small. Print only failures and a one-line summary.
Check script (one chapter, all, or a given path such as tools/sample/):
- Clears the chapter's old extracted files, extracts its files from content/ into
  code/, then builds and runs in a temporary folder, never in code/.
- A block can state its compiler (gcc, g++, arm-none-eabi-gcc), flags, arguments,
  environment variables, input, expected exit status, and whether it is build-only, should fail, has varying output or cannot
  be run. It can also be any named file (Makefile, CMakeLists.txt, .ld, .s).
- "console" blocks run shell commands on a fresh temporary copy of the chapter's code
  and compare their output. Use them for GCC stages, nm, objdump, make, CMake and GDB.
- "--fill" writes real output and step-through values into the .md and prints what
  changed. Leave these blank when writing, then read the changes and fix any text that
  disagrees. Never type output by hand.
- Step-through blocks list line numbers and variable names. Values come from GDB in
  batch mode, or printf traces if GDB is missing.
- Shows output as the reader sees it in a terminal, including typed input. Keep stdout
  and stderr apart when order matters: a crash can lose buffered output.
- Limits time, output size and file size, and kills the whole process group. Do not
  limit virtual memory, because AddressSanitizer needs a lot. Never uses sudo.
- A missing or too old tool is SKIPPED with the version needed, never PASS.
Build script: always rebuilds the whole site from content/ using the UI kit and copies
the CSS and JS into html/, so that folder works alone. A Markdown library is allowed at
build time. It can also save a "reader view" of a chapter, without solutions, quiz answers
and expected output, to tools/tmp/reader-view.md for the newbie. Never write chapter HTML by hand.
Try script: the reader runs it with a chapter and exercise number. It compiles their
file in my-work/ and compares its output with the expected output.

# WEBSITE AND UI KIT
- Design the kit ONCE, then reuse it on every page. No per-page CSS or redesign.
  Add a component only if no existing one fits, and record it in KIT.md.
- index.html (cover, contents, progress), one page per chapter, shared CSS and JS.
  Works offline by double-clicking: no server, CDN, external fonts, fetch() or
  JavaScript modules.
- Neat, modern, friendly. Body text 17-18px, lines of about 70 characters,
  light/dark mode, phone to desktop.
- Sidebar, previous/next, progress bar. Code with syntax colours, line numbers
  and a copy button. Escape <, > and &.
- Boxes with icon and label. Keyboard friendly, good contrast, reduced-motion support.
- Reusable activities: step-through code, memory visualiser, predict the output,
  find the bug, quiz with explanations, binary/hex and bit playground, hints and
  hidden solutions. Every activity must teach something.
- Three routes on index.html: first read, firmware, everything. [Deeper] and [Expert]
  sections are collapsed, with a site-wide "Core only" switch.
- Award points and badges for finished exercises and projects, not for clicking. Save
  progress in the browser, with reset; the site must still work if saving is unavailable.
- The page cannot run real C and must never suggest that it does.
- Diagrams: reusable SVG/HTML components driven by data in the .md.
  Pointer diagrams show name, address and value.

# CHAPTER TEMPLATE
Always: hook, goals, smallest example line by line, common mistakes,
exercises, quiz, one-screen summary and cheat sheet. Also at least one mental model
(and where it breaks down), one diagram and one tip or fun fact, placed where they
help most.
When the topic needs it, in any order: big picture, more examples (one new idea each),
memory view, step-through, real bug story, comparison table.
- No warm-up questions: each page starts with its actual content (reader's request,
  2026-12-30). Good questions go in the end quiz of their own chapter. PROGRESS.md keeps a recall bank: one line per chapter with its key idea,
  most common wrong belief and hook type.
- Put at least one true story in every chapter where one fits the topic: history, a famous bug
  or a real event (reader's request, 2026-12-30). Use a fun-fact or bug-story box, or the
  hook. Say what it teaches. Check the facts with a web search and note the source in
  PROGRESS.md. If no true story fits, leave it out. Never invent or stretch one.
- Vary the hook: a broken program, a question, a finished demo, a real bug. Never the
  same kind twice in a row.
- Put activities where a reader is likely to get it wrong, not by quota.
- From Part 2, add a short "In firmware" box wherever the topic matters on a chip.
- Size: one sitting (45-60 minutes), at most 5 new Core ideas, about 2,500-4,000 words
  of Core text. If the whole chapter would pass about 6,000 words, split it first.
- Mistakes: give the top 2-3 full treatment (wrong code -> what you see -> why -> fixed
  code -> how to avoid it). List others in one line each. Label wrong code
  "BROKEN - do not copy".

# EXERCISES
Each chapter climbs: (1) predict, then change a working program; (2) complete or
reorder a partial program; (3) fix a broken one; (4) write one from an empty file;
(5) optional challenge that mixes in an earlier chapter.
- Give starter files for 2 and 3. Hints come in steps: nudge, approach, solution.
- The check script proves that each solution passes and each starter does not.

# PROJECTS
- From Part 3, most part projects grow ONE program: a simulated device such as a
  thermostat. Menu loop -> reading history -> structs -> several files with saved
  settings -> CMake -> ring buffer -> registers -> state machine.
- Supply a checkpoint so a reader can join at any part. Where a part does not fit, build
  a small real tool instead (word counter, hex dump).
- From functions onward, test projects with assert.
- The final project is the finished device: driver, ring buffer, state machine and
  command line, built with CMake, running without real hardware.

# DIFFICULTY
Tag sections [Core], [Deeper] or [Expert]. [Core] text, exercises and quizzes never
depend on the other two. Put rarely used topics in short [Expert] boxes at the end of a
chapter, not in the main flow. Fine details of the C standard are usually [Deeper] or
[Expert]. Teach pointers slowly. Part quizzes mix in questions from all earlier parts.

# CODE TESTING
- Compile and run every complete example and solution. Good code: zero warnings at both
  -O0 and -O2. From the conversions chapter on, also show -Wconversion and -Wshadow.
- Run good PC code again with -g -fsanitize=address,undefined
  -fno-sanitize-recover=all. Any report is a FAIL, even if the output matches.
- Pick the tool that can see the bug: ASan/UBSan for bounds, lifetime and overflow;
  Valgrind for uninitialised reads (not on a sanitizer build); -fsanitize=thread, in
  a separate build, for data races; -O0 vs -O2 for aliasing. If no tool reports it, say
  so. A clean report does not prove code correct. For malloc-failure examples set
  ASAN_OPTIONS=allocator_may_return_null=1.
- BROKEN examples: show the real compiler message if there is one. If it compiles
  cleanly, say so and show the real report from the right tool. Match only the key error
  line, not addresses. Never present the result of undefined behaviour as guaranteed.
- Embedded reference target: ONE Arm Cortex-M3 board emulated by QEMU, such as
  mps2-an385. Use it throughout Parts 16-19; confirm it works before Part 16. Startup,
  linker, interrupt and RTOS code must build for it and run on it where QEMU models the
  hardware. Write drivers against simulated registers on the PC first. Say what the
  emulator cannot show and give optional steps for a real board.
- If something cannot be run, mark it "NOT TESTED" and say why.
- Check the results of scanf, malloc and fopen. Never use gets().

# REVIEW: TWO ROLES
Newbie (ONE sub-agent, fresh for each chapter). Create .claude/agents/newbie.md once
with: name newbie, a description, tools: Read, model: sonnet, omitClaudeMd: true if this
Claude Code version supports it, and these rules:
- Reads only the reader view it is given, plus the terms already taught (pasted into the
  request). Pretends to have no other C knowledge. Does not edit files.
- Does the quiz, predicts the marked outputs, tries one easy exercise, and explains the
  main idea back in 3 sentences.
- Returns its answers plus at most 10 points, worst first: unclear, seems off, term used
  before it was taught, or where it would give up. Quotes the location.
Senior (you, the writer, in the main session):
- Treat a wrong newbie answer as a fault in the chapter. Simplify the text for each
  valid doubt: fix the explanation, not just a word.
- Turn the best 2-3 doubts into a "You may be wondering" box.
- Review your own work too: technical errors, C17 correctness, and whether diagrams,
  code and text agree. Correct your own mistakes openly.
One round per chapter. Do a second round only for a major rewrite.

# WORKFLOW
1. If SPEC.md does not exist, save this prompt there. Create CLAUDE.md, PROGRESS.md and
   the newbie agent. Put in CLAUDE.md: when I say "Continue the book", read PROGRESS.md,
   KIT.md, VOICE.md (if it exists), SPEC.md from the top down to COVERAGE, and this
   chapter's lines in COVERAGE.md, then do the Next step.
   - Run git init (set a local name and email if none exist). Commit just before each STOP and
     before any change to tools/ or ui-kit/. Never push.
   - Check gcc (real GCC or clang?), g++, make, cmake, gdb, valgrind, sanitizers,
     python3, arm-none-eabi-gcc and QEMU. Record versions. List what is missing, which
     parts it affects, and the install commands for me to run in my own terminal. Never
     run sudo yourself. Python packages go in tools/.venv; git ignores it and tools/tmp/.
   - Suggest permission rules for only the check and build scripts, for me to approve.
     Never suggest turning permission checks off.
   - Do not wait for installs: go to step 2 and recheck the tools in step 3a.
2. Save the outline in PROGRESS.md, the topics in COVERAGE.md and a one-page design plan
   in KIT.md. Show a short summary with the number of chapters and expected sessions.
   STOP for approval.
3a. Build the UI kit and tools. Prove them on a tiny sample that uses every block type.
   The sample must include a wrong output, a warning, an endless loop and undefined
   behaviour in "good" code; the check script must report all four.
   Keep the sample in tools/sample/, outside content/. STOP.
3b. Write Chapter 1 plus a pilot of a hard section (the pointer swap example with memory
   diagram and step-through; reuse it later). Keep the pilot in
   tools/sample/ until its real chapter is written. Run the newbie review on both; for
   the pilot, give the newbie the terms that will have been taught by then. STOP for
   feedback. After approval, save VOICE.md (under 80 lines): one approved easy passage,
   one approved hard passage, and my feedback.
4. For each later chapter (and each wrap-up, project or appendix): write the .md one section at a time, saving each -> check
   with --fill -> newbie review -> senior fixes -> check again -> build -> update
   PROGRESS.md and COVERAGE.md -> git commit -> 3-line report. Then STOP.
   If it was the last chapter of a part, set Next step to "Part N wrap-up".
5. Part wrap-up, in its own session: project, mixed revision quiz, missing topics, and a browser check of links, buttons, dark mode
   and phone width. If no browser is available, say so. Commit and STOP.
6. After the last part, one per session: the final project, then each appendix. Then a
   last session: run the check and build scripts on the whole book, confirm every COVERAGE.md line is "reviewed", and list everything marked
   NOT TESTED. Commit and STOP.
- Update Next step after every stage, including the last finished section while writing.
  On resume, trust the files over PROGRESS.md if they disagree.
- At every STOP, tell me exactly what to type next (normally /clear, then "Continue the
  book"). If Next step is "waiting for approval", show the summary and ask again;
  "Continue the book" is not approval.
- After changing tools/, check all chapters.

# SAVE USAGE
- One chapter per session. At the start read PROGRESS.md, KIT.md, VOICE.md, SPEC.md from
  the top down to (not including) COVERAGE, and only this chapter's lines in
  COVERAGE.md. Open other files only when needed.
- No sub-agents except the newbie. No parallel agents.
- Do not reread or rewrite finished chapters unless there is a real error.
- Change files with small edits, not full rewrites. Keep command output short.
- Do not print chapter text in chat. Never save usage by cutting book content.

# DO NOT SKIP ANY TOPIC
- Turn every COVERAGE item below into a checklist in COVERAGE.md:
  topic -> chapter -> status (todo, written, tested, reviewed).
- A part is a group of chapters. Every topic must be explained, not just mentioned, with
  an example or diagram where it helps. Topics marked "overview", "basics" or "box" may
  be short, but not missing.
- Before finishing a chapter, check its topics against the list and update it.
- If a part has missing topics, write them before moving on.
- If you find a useful topic that is not listed, add it and tell me.
- Never drop or shorten a topic to save usage. Split the chapter instead.

# START
First run only (no PROGRESS.md yet): do steps 1 and 2, then stop.
Otherwise ignore this and follow the Next step in PROGRESS.md.

# COVERAGE (minimum)
This list is for coverage, not teaching order. Move topics between parts where teaching
order needs it. Follow these notes in the outline, and copy each one under the chapters
it affects in PROGRESS.md, because later sessions do not read this section:
- Chapter 1 gets one program running within minutes (offer an optional online compiler),
  then local setup. History, standards and compiler comparison come after that.
- Teach Parts 2-4 in two passes. Pass 1: int, double, char, printf, arithmetic,
  comparison, if, loops, simple functions. Pass 2, after functions: limits,
  representation, conversions, evaluation order, bitwise, floating-point detail,
  storage durations.
- Before `if`, use fixed values, not input. Teach checked scanf with `if`, and
  fgets + strtol after pointers.
- Introduce undefined behaviour early, with full detail in Part 13.
- Before arrays, give a short "find your crash" recipe: -g, sanitizers, GDB basics.
- Teach array and string basics, then pointers, then string and memory functions.
- Teach errno before files, structs before memory pools, and full linkage together with
  multiple files.
- Start Part 16 by blinking a simulated LED through a register, then explain startup
  code and linker scripts. Teach interrupt basics before timers and DMA.

1 Start: how computers run programs, what a process is, short history and uses of C,
  what the C standard is, binary/hex, basic terminal use, exit status, editors and IDEs,
  GCC vs Clang vs MSVC, setup, first program, a simple first look at the build
  (hello.c -> compiler -> program -> run), reading errors, how to think through a problem
2 Basics:
  - Comments, code layout, keywords, identifiers, reserved names
  - Variables, types, sizes and limits (limits.h, float.h, stdint.h), size_t, constants,
    literals with suffixes, adjacent string joining, characters and ASCII, char
    signedness, bool, input/output, safe input with fgets and strtol
  - Constant expressions, and why a const variable is not one in C17; lvalues and values
  - Integers: width, precision, padding, signed and unsigned ranges, unsigned
    wraparound vs signed overflow
  - Floating point: how it is stored, rounding errors, comparing, infinity, NaN,
    subnormals, hexadecimal floating literals
  - Every operator, including sizeof, conditional, comma, compound assignment and
    simple bitwise; short-circuit evaluation; precedence; order of evaluation;
    sequence points and unsequenced evaluation
  - Conversions: implicit, casts, integer promotion, conversion rank, usual
    arithmetic conversions, safe conversions, signed/unsigned traps
  - Box: digraphs, trigraphs, iso646.h
3 Control flow: expression, compound and null statements, if, switch and fall-through,
  while, do-while, for, nested loops, break, continue, goto, off-by-one errors, loop
  invariants, Duff's device (box)
4 Functions: forms of main, prototypes, f() vs f(void), parameters, pass by value,
  return, scope, lifetime, the four storage durations, initialisation rules (static
  starts at zero, automatic does not), linkage, auto, register, static, extern,
  _Noreturn, __func__, recursion, temporary lifetime (box)
5 Arrays and strings: 1D, 2D, initialisers, array-to-pointer decay, variable-length
  arrays, arrays of strings, ragged vs 2D, string literals, escape sequences, string
  functions, strtok hazards, memcpy vs memmove, sprintf vs snprintf, sscanf, buffer
  overflow, character sets, Unicode, UTF-8, wide characters, uchar.h, character
  conversion, Linux vs Windows text, POSIX string functions; box: Annex K and Microsoft
  string functions, and why they are rarely available
6 Pointers: addresses, NULL, the swap example (why the first attempt fails), arithmetic,
  one-past-the-end, valid comparisons, subtraction and conversions, arrays vs pointers,
  passing arrays, array parameters with static, pointer to array vs array of pointers,
  const correctness, double, function pointers and callbacks, void, uintptr_t,
  ptrdiff_t, first look at restrict, variably modified types, reading declarations,
  pointer provenance (box)
7 Memory:
  - Full chapter "How memory behaves in C": code, read-only data, data, BSS, heap
    and stack; stack frames; growth; where each variable lives; lifetime;
    stack vs heap; stack overflow; alignment, _Alignas, _Alignof, max_align_t; virtual
    vs physical memory; cache basics; PC vs microcontroller memory
  - Full chapter on dynamic memory: malloc, calloc, realloc (through a temporary
    pointer), size overflow, free, aligned_alloc, reallocarray, how a heap manager
    works, memory states, ownership, leaks, dangling pointers, double free,
    fragmentation, memory pools, alloca and its dangers, Valgrind, dmalloc (one
    sentence), safety-critical systems
8 Custom types: struct, nested struct, assignment and comparison, union, anonymous
  members, tagged unions, enum, enum flags, typedef, tags and their namespace, padding,
  bit-fields, designated initialisers, compound literals, flexible array members,
  incomplete and opaque types, offsetof, container_of
9 Larger programs and how they are built:
  - Full chapter "How a compiler works": why it is needed, compiler vs interpreter,
    tokens, syntax tree, meaning and type checks, intermediate code, optimisation,
    assembly output, why errors and warnings appear, what a compiler cannot catch.
    The abstract machine, observable behaviour and the as-if rule: what the optimiser
    may remove or reorder (delay loops, dead stores, overflow checks).
    Follow one small line of C through every step.
  - Full chapter "How the build works": preprocess -> compile -> assemble -> link
    -> load -> run. Show the real file after each stage (.i, .s, .o, executable).
    Translation phases and units, object files, symbols, symbol tables, relocation,
    static vs dynamic linking, symbol visibility, library search paths, the loader, what
    runs before main, debug vs release builds, incremental builds. Compiler errors vs
    linker errors vs runtime errors, including "undefined reference" and "multiple
    definition". Tentative definitions, one definition per symbol, -fno-common.
  - inline basics, before headers
  - Full chapter "Header files": why they exist, declaration vs definition, what
    #include really does (text copy), <...> vs "...", search paths, include guards
    and #pragma once, what belongs in .h and .c, extern variables, static and
    inline functions in headers, circular includes, forward declarations,
    self-contained headers, standard headers vs libraries (why math.h may still
    need -lm). Build a 3-file example step by step.
  - Preprocessor: macros and their traps, do { } while (0), # and ## operators, variadic
    macros, X-macros, conditional compilation, #undef, #error, #line, #pragma, _Pragma,
    predefined macros, feature-test macros and what -std=c17 hides
  - Program design: multiple files, static/extern, coupling, cohesion, code reuse,
    data abstraction, API design, static and shared libraries
  - Files: streams, stdin/stdout/stderr, buffering (and output lost in a crash), setvbuf,
    flushing, EOF vs error, ungetc, perror, stream orientation, text and binary files,
    fscanf, file position, remove and rename, temporary files, serialisation, endianness
  - Command-line arguments, environment variables
10 Standard library tour (reference): every standard header at least briefly; ctype,
  wctype, string, math, time and the year 2038 problem, stdlib, strtol family vs atoi,
  errno, strerror, assert, limits, stdint, inttypes, locale, random numbers, qsort,
  bsearch, exit, quick_exit, atexit, abort, system, vprintf family, short looks at
  complex, fenv and tgmath
11 Build tools:
  - Full GCC chapter: driving each build stage with -E -S -c -o; warnings; -std;
    -O levels; -g; -I -L -l -D; sanitizers; dependency flags (-MMD -MP), linker,
    security and target flags (-mcpu -mthumb -mfpu -mfloat-abi); -ffreestanding,
    -nostdlib, -ffunction-sections, -fdata-sections, --gc-sections, -fstack-usage,
    -flto, -fPIC; map files; objdump, nm, size; common errors; flag cheat sheet;
    ready-made flag sets for learning, debug, release and embedded
  - Make basics
  - Full CMake chapter: why it exists, CMakeLists.txt, targets, libraries, include
    paths, PUBLIC/PRIVATE/INTERFACE, build types, options, subfolders, tests, presets,
    toolchain files, install, FetchContent, Ninja, compile_commands.json, common errors
  - Git basics; pkg-config (box)
12 Debugging, testing and analysis: a debugging method, GDB, watchpoints, backtraces,
  core dumps, strace, runtime vs static assertions, unit testing, code coverage, static
  analysis (-fanalyzer, clang-tidy, cppcheck), dynamic analysis, reading sanitizer
  reports, ThreadSanitizer, fuzzing basics, logging
13 Advanced C:
  - Portability: undefined, unspecified, implementation-defined and locale-specific
    behaviour, compiler extensions, hosted vs freestanding, Annex F and J (box)
  - Object representation, trap representations, effective type, compatible and
    composite types, strict aliasing, type punning with memcpy and unions
  - Advanced bitwise work, volatile, const volatile, restrict, inline linkage rules,
    variadic functions, _Generic, signals, sig_atomic_t, setjmp/longjmp
  - C11 threads (mutexes, condition variables, call_once), _Thread_local, data races,
    deadlock, atomics, compare-exchange, fences, memory ordering basics
  - Calling conventions and ABI, reading simple assembly, inline assembly, C with C++
  - Full C23 coverage: attributes, nullptr, bool/true/false, static_assert, alignas and
    thread_local keywords, constexpr, auto type inference, typeof, enums with a fixed
    type, _BitInt, decimal floating types, binary literals, digit separators, empty
    initialiser {}, f() meaning f(void), #embed, #warning, #elifdef, __has_include,
    __VA_OPT__, unreachable(), <stdbit.h>, <stdckdint.h>, char8_t, new printf formats,
    strdup, memccpy, memset_explicit, free_sized, free_aligned_sized, realloc size 0,
    tag compatibility, two's complement, removal of K&R functions, IEEE floating-point
    changes
14 Data structures: dynamic array, linked list, doubly linked and intrusive lists,
  stack, queue, ring buffer, hash table and collisions, tree, balanced tree overview,
  heap, graph basics, searching, sorting, Big-O
15 System programming basics (Linux): system calls and errno, file descriptors (open,
  read, write, close), partial reads and EINTR, permissions, stat, directories, processes
  (fork, exec, wait), zombies, pipes, sigaction and async-signal-safe functions,
  pthreads, mmap, shared memory, select/poll/epoll, TCP and UDP sockets, clock_gettime,
  termios serial ports, ioctl, dlopen, overview of kernel modules, drivers, device tree
16 Embedded foundations:
  - What firmware is, microcontroller parts, clocks, enabling peripheral clocks, reading
    datasheets and simple schematics, pull-ups, open-drain, pin alternate functions
  - Registers, memory-mapped I/O, bit masks, read-modify-write hazards, write-1-to-clear,
    reserved bits, set/clear registers, register structs, why bit-fields are risky here,
    endianness, fixed-width types, CMSIS and vendor headers
  - Startup code (copy .data, zero .bss), vector table, linker scripts, VMA vs LMA, KEEP,
    linker symbols used from C, GCC attributes (section, weak, alias, used, packed,
    aligned, noinline, interrupt), unaligned access, running code from RAM
  - ELF/HEX/BIN files, boot process, cross-compiling, newlib and newlib-nano, syscall
    stubs, printf without an OS, semihosting, flashing
17 Embedded peripherals: GPIO, button debounce, timers, input capture, encoder mode, RTC,
  PWM, ADC/DAC, UART (framing, baud error), RS-485 overview, SPI and its modes, I2C
  (clock stretching, bus recovery), CAN overview, DMA, internal flash/EEPROM and wear;
  overviews: I2S, SDIO, Ethernet/lwIP, BLE, PCIe, USB
18 Embedded software design: interrupts, interrupt controller (NVIC), priorities, nesting,
  tail-chaining, latency and jitter, ISR rules, SysTick, SVC, PendSV, privilege levels,
  MSP and PSP, critical sections, race conditions, volatile is not atomic, memory
  barriers, DMA and cache issues, double buffering, polling vs interrupt vs DMA, state
  machines, super loop, driver layers and HAL, static allocation, stack usage,
  fixed-point and Q formats, saturation, CRC, watchdog, brown-out reset, low power, fault
  handling, decoding a HardFault, MPU overview, RISC-V differences (box)
19 RTOS and production firmware: hard vs soft real time, tasks, tick and context switch,
  scheduling, rate-monotonic overview, worst-case execution time, queues, mutex,
  semaphore, event groups, software timers, ISR-safe calls, stack overflow checks,
  deadlock, priority inversion, a FreeRTOS example, Zephyr mention, bootloader, firmware
  update, A/B images, rollback, image signing, secure boot overview, JTAG/SWD, OpenOCD
  and gdbserver, logic analyser basics, MISRA C overview
20 Good practice: error handling, mocking hardware, hardware-in-the-loop testing, CI,
  secure and clean code, CERT C, Common Weakness Enumeration (CWE), documentation and
  Doxygen, clang-format, profiling and optimisation, reading other people's code, what to
  learn next
Appendices: glossary, precedence, printf/scanf formats, library reference, common
errors, GCC flags, CMake and GDB cheat sheets, bit tricks.
