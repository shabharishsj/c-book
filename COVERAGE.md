# Coverage checklist

One line per topic: `chapter | status | topic`. Status: todo, written, tested, reviewed.
To see one chapter, search for its ID at the start of a line, for example `06-02 |`.
A few topics appear twice on purpose: a "first look" early and the full lesson later.
Before finishing a chapter, check its text against its lines here and update them.

## Part 1: Start
01-01 | reviewed | one program running within minutes
01-01 | reviewed | optional online compiler
01-01 | reviewed | first program line by line
01-01 | reviewed | what a program is
01-02 | reviewed | setup on Windows with WSL
01-02 | reviewed | setup on Linux
01-02 | reviewed | setup on macOS with a Linux container or VM
01-02 | reviewed | editors and IDEs
01-03 | reviewed | basic terminal use
01-03 | reviewed | files and folders
01-03 | reviewed | exit status
01-04 | reviewed | how computers run programs
01-04 | reviewed | what a process is
01-04 | reviewed | simple first look at the build (hello.c -> compiler -> program -> run)
01-05 | reviewed | reading errors
01-05 | reviewed | errors vs warnings
01-05 | reviewed | fix the first error first
01-06 | reviewed | binary
01-06 | reviewed | hex
01-06 | reviewed | bits and bytes
01-07 | reviewed | how to think through a problem
01-07 | reviewed | steps before code
01-07 | reviewed | tracing by hand
01-08 | reviewed | short history of C
01-08 | reviewed | uses of C
01-08 | reviewed | what the C standard is
01-08 | reviewed | GCC vs Clang vs MSVC
01-99 | reviewed | part project and mixed revision quiz

## Part 2: Basics (first pass)
02-01 | reviewed | variables
02-01 | reviewed | int
02-01 | reviewed | initialisation and assignment
02-01 | reviewed | reading an uninitialised variable
02-02 | reviewed | comments
02-02 | reviewed | code layout
02-02 | reviewed | keywords
02-02 | reviewed | identifiers
02-02 | reviewed | reserved names
02-02 | reviewed | box: digraphs, trigraphs, iso646.h
02-03 | reviewed | output with printf
02-03 | reviewed | format specifiers
02-03 | reviewed | width and precision in printf
02-03 | reviewed | format mismatch
02-04 | reviewed | arithmetic operators
02-04 | reviewed | integer division and remainder
02-04 | reviewed | division by zero
02-04 | reviewed | compound assignment
02-04 | reviewed | increment and decrement
02-04 | reviewed | first look at precedence
02-05 | reviewed | double
02-05 | reviewed | floating literals
02-05 | reviewed | mixing int and double
02-05 | reviewed | first rounding surprise
02-05 | reviewed | first look at casts
02-06 | reviewed | characters and ASCII
02-06 | reviewed | char
02-06 | reviewed | character constants
02-06 | reviewed | simple escape sequences
02-07 | reviewed | bool
02-07 | reviewed | stdbool.h
02-07 | reviewed | comparison operators
02-07 | reviewed | = vs ==
02-08 | reviewed | undefined behaviour introduced early
02-08 | reviewed | unspecified and implementation-defined, first look
02-99 | reviewed | part project and mixed revision quiz

## Part 3: Control flow
03-01 | reviewed | if
03-01 | reviewed | else
03-01 | reviewed | expression statements
03-01 | reviewed | compound statements
03-01 | reviewed | null statements
03-01 | reviewed | dangling else
03-02 | reviewed | logical operators
03-02 | reviewed | short-circuit evaluation
03-02 | reviewed | conditional operator
03-03 | reviewed | input with checked scanf
03-03 | reviewed | what & means here (full story in 06-01)
03-03 | reviewed | leftover input
03-04 | reviewed | switch
03-04 | reviewed | fall-through
03-04 | reviewed | default
03-05 | reviewed | while
03-05 | reviewed | do-while
03-05 | reviewed | endless loops
03-05 | reviewed | input validation loop
03-06 | reviewed | for
03-06 | reviewed | off-by-one errors
03-06 | reviewed | choosing a loop
03-07 | reviewed | nested loops
03-07 | reviewed | break
03-07 | reviewed | continue
03-08 | reviewed | loop invariants
03-08 | reviewed | goto
03-08 | reviewed | box: Duff's device
03-99 | reviewed | part project and mixed revision quiz

## Part 4: Functions, then basics (second pass)
04-01 | reviewed | functions: define and call
04-01 | reviewed | parameters
04-01 | reviewed | return
04-01 | reviewed | void functions
04-02 | reviewed | prototypes
04-02 | reviewed | f() vs f(void)
04-02 | reviewed | pass by value
04-02 | reviewed | forms of main
04-03 | reviewed | scope
04-03 | reviewed | lifetime
04-03 | reviewed | shadowing and -Wshadow
04-03 | reviewed | global variables
04-04 | reviewed | breaking a problem into functions
04-04 | reviewed | assert, first use
04-04 | reviewed | __func__
04-04 | reviewed | _Noreturn
04-05 | reviewed | recursion
04-05 | reviewed | call stack, first look
04-05 | reviewed | recursion vs loops
04-06 | reviewed | types and sizes
04-06 | reviewed | limits.h
04-06 | reviewed | stdint.h
04-06 | reviewed | size_t
04-06 | reviewed | sizeof
04-06 | reviewed | literals with suffixes
04-06 | reviewed | matching printf formats
04-07 | reviewed | width, precision, padding
04-07 | reviewed | signed and unsigned ranges
04-07 | reviewed | two's complement
04-07 | reviewed | unsigned wraparound vs signed overflow
04-07 | reviewed | char signedness
04-08 | reviewed | implicit conversions
04-08 | reviewed | casts
04-08 | reviewed | integer promotion
04-08 | reviewed | conversion rank
04-08 | reviewed | usual arithmetic conversions
04-08 | reviewed | -Wconversion
04-09 | reviewed | safe conversions
04-09 | reviewed | signed/unsigned traps
04-09 | reviewed | range checks before converting
04-09 | reviewed | double to int
04-10 | reviewed | precedence
04-10 | reviewed | order of evaluation
04-10 | reviewed | sequence points
04-10 | reviewed | unsequenced evaluation
04-10 | reviewed | comma operator
04-10 | reviewed | every operator collected in one table
04-11 | reviewed | lvalues and values
04-11 | reviewed | constants: const, enum, #define first look
04-11 | reviewed | constant expressions
04-11 | reviewed | why a const variable is not a constant expression in C17
04-12 | reviewed | simple bitwise operators
04-12 | reviewed | shifts and their limits
04-12 | reviewed | masks in hex or with shifts
04-13 | reviewed | how floating point is stored
04-13 | reviewed | float and long double
04-13 | reviewed | rounding errors
04-13 | reviewed | comparing floating-point values
04-14 | reviewed | infinity
04-14 | reviewed | NaN
04-14 | reviewed | subnormals
04-14 | reviewed | hexadecimal floating literals
04-14 | reviewed | float.h
04-15 | reviewed | the four storage durations
04-15 | reviewed | initialisation rules (static starts at zero, automatic does not)
04-15 | reviewed | static
04-15 | reviewed | auto
04-15 | reviewed | register
04-15 | reviewed | extern, first look
04-15 | reviewed | linkage, first look
04-15 | reviewed | box: temporary lifetime
04-99 | reviewed | part project and mixed revision quiz

## Part 5: Arrays and strings
05-01 | reviewed | recipe before arrays: -g
05-01 | reviewed | sanitizers, first use
05-01 | reviewed | GDB basics
05-02 | reviewed | 1D arrays
05-02 | reviewed | array initialisers
05-02 | reviewed | out-of-bounds access
05-02 | reviewed | counting elements with sizeof
05-03 | reviewed | array-to-pointer decay, first look
05-03 | reviewed | passing an array and its length
05-03 | reviewed | sum, find and maximum patterns
05-04 | reviewed | 2D arrays
05-04 | reviewed | nested initialisers
05-04 | reviewed | row order in memory
05-04 | reviewed | variable-length arrays
05-05 | reviewed | strings and the ending zero
05-05 | reviewed | string literals
05-05 | reviewed | adjacent string joining
05-05 | reviewed | escape sequences in full
05-05 | reviewed | read-only literals
05-05 | reviewed | buffer overflow
05-06 | reviewed | writing your own length, copy and compare
05-06 | reviewed | arrays of strings as a 2D array
05-06 | reviewed | reading a word with a width limit
05-99 | reviewed | part project and mixed revision quiz

## Part 6: Pointers, then text
06-01 | reviewed | addresses
06-01 | reviewed | & and *
06-01 | reviewed | NULL
06-01 | reviewed | wild pointers
06-02 | reviewed | the swap example and why the first attempt fails
06-02 | reviewed | pointer parameters
06-02 | reviewed | returning several results
06-03 | reviewed | pointer arithmetic
06-03 | reviewed | one-past-the-end
06-03 | reviewed | valid comparisons
06-03 | reviewed | pointer subtraction
06-03 | reviewed | ptrdiff_t
06-04 | reviewed | arrays vs pointers
06-04 | reviewed | array-to-pointer decay in full
06-04 | reviewed | passing arrays
06-04 | reviewed | array parameters with static
06-05 | reviewed | const correctness
06-05 | reviewed | pointer to const vs const pointer
06-06 | reviewed | double pointers
06-06 | reviewed | arrays of strings with pointers
06-06 | reviewed | ragged vs 2D
06-07 | reviewed | reading declarations
06-07 | reviewed | pointer to array vs array of pointers
06-07 | reviewed | variably modified types
06-08 | reviewed | function pointers
06-08 | reviewed | callbacks
06-08 | reviewed | tables of functions
06-09 | reviewed | void pointers
06-09 | reviewed | pointer conversions
06-09 | reviewed | uintptr_t
06-09 | reviewed | box: pointer provenance
06-10 | reviewed | string functions: strlen, strcmp, strcpy, strcat, strchr, strstr
06-10 | reviewed | strncpy trap
06-10 | reviewed | ctype first look
06-11 | reviewed | memcpy vs memmove
06-11 | reviewed | memset
06-11 | reviewed | memcmp
06-11 | reviewed | first look at restrict
06-12 | reviewed | sprintf vs snprintf
06-12 | reviewed | sscanf
06-12 | reviewed | strtok hazards
06-12 | reviewed | POSIX string functions
06-12 | reviewed | box: Annex K and Microsoft string functions, and why rarely available
06-13 | reviewed | safe input with fgets and strtol
06-13 | reviewed | errno, first look
06-13 | reviewed | a reusable read_int
06-14 | reviewed | character sets
06-14 | reviewed | Unicode
06-14 | reviewed | UTF-8
06-14 | reviewed | Linux vs Windows text
06-15 | reviewed | wide characters
06-15 | reviewed | uchar.h
06-15 | reviewed | character conversion
06-99 | reviewed | part project and mixed revision quiz

## Part 7: Memory
07-01 | reviewed | code, read-only data, data, BSS, heap and stack
07-01 | reviewed | where each variable lives
07-01 | reviewed | lifetime and memory
07-01 | reviewed | stack vs heap
07-01 | reviewed | growth of stack and heap
07-02 | reviewed | malloc
07-02 | reviewed | calloc
07-02 | reviewed | free
07-02 | reviewed | checking for failure
07-02 | reviewed | memory states
07-03 | reviewed | realloc through a temporary pointer
07-03 | reviewed | size overflow
07-03 | reviewed | reallocarray
07-04 | reviewed | ownership
07-04 | reviewed | leaks
07-04 | reviewed | dangling pointers
07-04 | reviewed | double free
07-04 | reviewed | Valgrind
07-04 | reviewed | dmalloc (one sentence)
07-05 | reviewed | stack frames
07-05 | reviewed | stack overflow
07-05 | reviewed | alloca and its dangers
07-06 | reviewed | how a heap manager works
07-06 | reviewed | fragmentation
07-06 | reviewed | dynamic memory in safety-critical systems
07-07 | reviewed | alignment
07-07 | reviewed | _Alignas
07-07 | reviewed | _Alignof
07-07 | reviewed | max_align_t
07-07 | reviewed | aligned_alloc
07-08 | reviewed | virtual vs physical memory
07-08 | reviewed | cache basics
07-08 | reviewed | PC vs microcontroller memory
07-99 | reviewed | part project and mixed revision quiz

## Part 8: Custom types
08-01 | reviewed | struct
08-01 | reviewed | members and dot
08-01 | reviewed | arrays of structs
08-02 | reviewed | struct assignment and comparison
08-02 | reviewed | nested struct
08-02 | reviewed | pointers to structs and ->
08-03 | reviewed | designated initialisers
08-03 | reviewed | compound literals
08-03 | reviewed | typedef
08-03 | reviewed | tags and their namespace
08-04 | reviewed | enum
08-04 | reviewed | enum flags
08-04 | reviewed | enums with switch
08-05 | reviewed | union
08-05 | reviewed | tagged unions
08-05 | reviewed | anonymous members
08-06 | reviewed | padding
08-06 | reviewed | offsetof
08-06 | reviewed | ordering members
08-07 | reviewed | bit-fields
08-07 | reviewed | what is implementation-defined about them
08-08 | reviewed | incomplete types
08-08 | reviewed | opaque types
08-08 | reviewed | structs that point to their own type
08-09 | reviewed | flexible array members
08-09 | reviewed | container_of
08-10 | reviewed | memory pools
08-10 | reviewed | free lists
08-10 | reviewed | pool vs malloc
08-99 | reviewed | part project and mixed revision quiz

## Part 9: Larger programs and how they are built
09-01 | reviewed | why a compiler is needed
09-01 | reviewed | compiler vs interpreter
09-01 | reviewed | tokens
09-01 | reviewed | syntax tree
09-01 | reviewed | meaning and type checks
09-01 | reviewed | intermediate code
09-01 | reviewed | assembly output
09-01 | reviewed | why errors and warnings appear
09-01 | reviewed | what a compiler cannot catch
09-01 | reviewed | one line of C through every step
09-02 | reviewed | optimisation
09-02 | reviewed | the abstract machine
09-02 | reviewed | observable behaviour
09-02 | reviewed | the as-if rule
09-02 | reviewed | removed or reordered: delay loops, dead stores, overflow checks
09-03 | reviewed | preprocess, compile, assemble, link, load, run
09-03 | reviewed | the real file after each stage (.i, .s, .o, executable)
09-03 | reviewed | translation phases and units
09-03 | reviewed | compiler errors vs linker errors vs runtime errors
09-04 | reviewed | object files
09-04 | reviewed | symbols
09-04 | reviewed | symbol tables
09-04 | reviewed | relocation
09-04 | reviewed | undefined reference
09-04 | reviewed | multiple definition
09-04 | reviewed | tentative definitions
09-04 | reviewed | one definition per symbol
09-04 | reviewed | -fno-common
09-05 | reviewed | static vs dynamic linking
09-05 | reviewed | symbol visibility
09-05 | reviewed | library search paths
09-05 | reviewed | the loader
09-05 | reviewed | what runs before main
09-05 | reviewed | debug vs release builds
09-05 | reviewed | incremental builds
09-06 | reviewed | inline basics, before headers
09-06 | reviewed | static inline
09-07 | reviewed | why headers exist
09-07 | reviewed | declaration vs definition
09-07 | reviewed | what #include really does (text copy)
09-07 | reviewed | <...> vs "..."
09-07 | reviewed | include search paths
09-07 | reviewed | include guards and #pragma once
09-07 | reviewed | what belongs in .h and .c
09-07 | reviewed | a 3-file example step by step
09-08 | reviewed | static and inline functions in headers
09-08 | reviewed | circular includes
09-08 | reviewed | forward declarations
09-08 | reviewed | self-contained headers
09-08 | reviewed | standard headers vs libraries (why math.h may still need -lm)
09-09 | reviewed | full linkage: internal, external, none
09-09 | reviewed | static and extern across files
09-09 | reviewed | extern variables in headers
09-10 | reviewed | macros and their traps
09-10 | reviewed | do { } while (0)
09-10 | reviewed | #undef
09-10 | reviewed | macro vs function
09-11 | reviewed | # and ## operators
09-11 | reviewed | variadic macros
09-11 | reviewed | X-macros
09-12 | reviewed | conditional compilation
09-12 | reviewed | #error
09-12 | reviewed | #line
09-12 | reviewed | #pragma
09-12 | reviewed | _Pragma
09-12 | reviewed | predefined macros
09-12 | reviewed | feature-test macros and what -std=c17 hides
09-13 | reviewed | multiple files
09-13 | reviewed | coupling
09-13 | reviewed | cohesion
09-13 | reviewed | code reuse
09-13 | reviewed | data abstraction
09-13 | reviewed | API design
09-14 | reviewed | static libraries
09-14 | reviewed | shared libraries
09-14 | reviewed | using your own library
09-15 | reviewed | errno in full, before files
09-15 | reviewed | perror
09-15 | reviewed | strerror
09-16 | reviewed | streams
09-16 | reviewed | stdin/stdout/stderr
09-16 | reviewed | text files
09-16 | reviewed | EOF vs error
09-16 | reviewed | ungetc
09-16 | reviewed | fscanf
09-17 | reviewed | buffering (and output lost in a crash)
09-17 | reviewed | setvbuf
09-17 | reviewed | flushing
09-17 | reviewed | stream orientation
09-18 | reviewed | text vs binary files
09-18 | reviewed | file position
09-18 | reviewed | remove and rename
09-18 | reviewed | temporary files
09-19 | reviewed | serialisation
09-19 | reviewed | endianness
09-19 | reviewed | file format versions
09-20 | reviewed | command-line arguments
09-20 | reviewed | environment variables
09-99 | reviewed | part project and mixed revision quiz

## Part 10: Standard library tour
10-01 | reviewed | every standard header at least briefly
10-01 | reviewed | assert.h
10-01 | reviewed | limits.h
10-01 | reviewed | stdint.h recap
10-01 | reviewed | stdlib.h tour
10-02 | reviewed | ctype in full
10-02 | reviewed | string.h leftovers: strspn, strcspn, strpbrk
10-02 | reviewed | the unsigned char rule
10-03 | reviewed | strtol family vs atoi
10-03 | reviewed | strtod
10-03 | reviewed | inttypes.h
10-04 | reviewed | math.h
10-04 | reviewed | rounding functions
10-04 | reviewed | math errors
10-05 | reviewed | random numbers
10-05 | reviewed | rand limits and seeds
10-05 | reviewed | fair ranges
10-05 | reviewed | when rand is not safe
10-06 | reviewed | qsort
10-06 | reviewed | bsearch
10-06 | reviewed | comparison functions that do not overflow
10-07 | reviewed | time.h
10-07 | reviewed | the year 2038 problem
10-07 | reviewed | strftime
10-07 | reviewed | measuring with clock
10-08 | reviewed | exit
10-08 | reviewed | quick_exit
10-08 | reviewed | atexit
10-08 | reviewed | abort
10-08 | reviewed | system
10-09 | reviewed | locale
10-09 | reviewed | wctype
10-09 | reviewed | wide text functions
10-10 | reviewed | variadic functions
10-10 | reviewed | vprintf family
10-10 | reviewed | format attribute
10-11 | reviewed | complex
10-11 | reviewed | fenv
10-11 | reviewed | tgmath
10-99 | reviewed | part project and mixed revision quiz

## Part 11: Build tools
11-01 | reviewed | driving each build stage with -E -S -c -o
11-01 | reviewed | warnings
11-01 | reviewed | -std
11-01 | reviewed | common GCC errors
11-02 | reviewed | -O levels
11-02 | reviewed | -g
11-02 | reviewed | -I -L -l -D
11-02 | reviewed | sanitizer flags
11-03 | reviewed | linker flags
11-03 | reviewed | -ffunction-sections
11-03 | reviewed | -fdata-sections
11-03 | reviewed | --gc-sections
11-03 | reviewed | -flto
11-03 | reviewed | -fPIC
11-03 | reviewed | map files
11-03 | reviewed | objdump, nm, size
11-04 | reviewed | security flags
11-04 | reviewed | target flags (-mcpu -mthumb -mfpu -mfloat-abi)
11-04 | reviewed | -ffreestanding
11-04 | reviewed | -nostdlib
11-04 | reviewed | -fstack-usage
11-04 | reviewed | flag cheat sheet
11-04 | reviewed | ready-made flag sets for learning, debug, release and embedded
11-05 | reviewed | Make basics: rules, targets, variables
11-05 | reviewed | timestamps
11-06 | reviewed | pattern rules
11-06 | reviewed | dependency flags (-MMD -MP)
11-06 | reviewed | common Make errors
11-07 | reviewed | why CMake exists
11-07 | reviewed | CMakeLists.txt
11-07 | reviewed | targets
11-07 | reviewed | build types
11-07 | reviewed | Ninja
11-08 | reviewed | CMake libraries
11-08 | reviewed | include paths
11-08 | reviewed | PUBLIC/PRIVATE/INTERFACE
11-08 | reviewed | subfolders
11-08 | reviewed | box: pkg-config
11-09 | reviewed | CMake options
11-09 | reviewed | CMake tests
11-09 | reviewed | presets
11-09 | reviewed | compile_commands.json
11-10 | reviewed | toolchain files
11-10 | reviewed | install
11-10 | reviewed | FetchContent
11-10 | reviewed | common CMake errors
11-11 | reviewed | Git basics
11-11 | reviewed | commits and history
11-11 | reviewed | branches
11-11 | reviewed | what to ignore
11-99 | reviewed | part project and mixed revision quiz

## Part 12: Debugging, testing and analysis
12-01 | reviewed | a debugging method
12-01 | reviewed | making a bug small
12-01 | reviewed | bisecting
12-02 | reviewed | GDB in depth
12-02 | reviewed | watchpoints
12-02 | reviewed | conditional breakpoints
12-03 | reviewed | backtraces
12-03 | reviewed | core dumps
12-03 | reviewed | strace
12-04 | reviewed | runtime vs static assertions
12-04 | reviewed | logging
12-04 | reviewed | log levels
12-05 | reviewed | unit testing
12-05 | reviewed | a tiny test runner
12-05 | reviewed | testing edge cases
12-06 | reviewed | code coverage
12-06 | reviewed | fuzzing basics
12-07 | reviewed | static analysis
12-07 | reviewed | -fanalyzer
12-07 | reviewed | clang-tidy
12-07 | reviewed | cppcheck
12-07 | reviewed | false alarms
12-08 | reviewed | dynamic analysis
12-08 | reviewed | reading sanitizer reports
12-08 | reviewed | which tool finds which bug
12-99 | reviewed | part project and mixed revision quiz

## Part 13: Advanced C
13-01 | reviewed | undefined, unspecified, implementation-defined and locale-specific behaviour
13-01 | reviewed | compiler extensions
13-01 | reviewed | hosted vs freestanding
13-01 | reviewed | box: Annex F and J
13-02 | reviewed | undefined behaviour in full detail
13-02 | reviewed | how the optimiser uses it
13-02 | reviewed | a catalogue of common cases
13-03 | reviewed | object representation
13-03 | reviewed | trap representations
13-03 | reviewed | type punning with memcpy and unions
13-04 | reviewed | effective type
13-04 | reviewed | strict aliasing
13-04 | reviewed | -fno-strict-aliasing
13-05 | reviewed | compatible and composite types
13-05 | reviewed | _Generic
13-06 | reviewed | advanced bitwise work
13-06 | reviewed | fields, counts and rotations
13-06 | reviewed | power-of-two tricks
13-07 | reviewed | volatile
13-07 | reviewed | const volatile
13-07 | reviewed | what volatile does not do
13-08 | reviewed | restrict in full
13-08 | reviewed | inline linkage rules
13-09 | reviewed | signals
13-09 | reviewed | sig_atomic_t
13-09 | reviewed | what a handler may do
13-10 | reviewed | setjmp/longjmp
13-10 | reviewed | which variables survive
13-11 | reviewed | C11 threads
13-11 | reviewed | data races
13-11 | reviewed | mutexes
13-11 | reviewed | ThreadSanitizer
13-12 | reviewed | condition variables
13-12 | reviewed | call_once
13-12 | reviewed | _Thread_local
13-12 | reviewed | deadlock
13-13 | reviewed | atomics
13-13 | reviewed | compare-exchange
13-14 | reviewed | fences
13-14 | reviewed | memory ordering basics
13-15 | reviewed | calling conventions and ABI
13-15 | reviewed | reading simple assembly
13-16 | reviewed | inline assembly
13-16 | reviewed | operands and clobbers
13-17 | reviewed | C with C++
13-17 | reviewed | extern "C"
13-17 | reviewed | where the languages differ
13-18 | reviewed | bool/true/false keywords
13-18 | reviewed | nullptr
13-18 | reviewed | static_assert keyword
13-18 | reviewed | alignas and thread_local keywords
13-18 | reviewed | binary literals
13-18 | reviewed | digit separators
13-18 | reviewed | empty initialiser {}
13-19 | reviewed | constexpr
13-19 | reviewed | auto type inference
13-19 | reviewed | typeof
13-19 | reviewed | enums with a fixed type
13-19 | reviewed | _BitInt
13-19 | reviewed | decimal floating types
13-20 | reviewed | attributes
13-20 | reviewed | #embed
13-20 | reviewed | #warning
13-20 | reviewed | #elifdef
13-20 | reviewed | __has_include
13-20 | reviewed | __VA_OPT__
13-20 | reviewed | unreachable()
13-21 | reviewed | <stdbit.h>
13-21 | reviewed | <stdckdint.h>
13-21 | reviewed | char8_t
13-21 | reviewed | new printf formats
13-21 | reviewed | strdup
13-21 | reviewed | memccpy
13-21 | reviewed | memset_explicit
13-21 | reviewed | free_sized
13-21 | reviewed | free_aligned_sized
13-22 | reviewed | f() meaning f(void)
13-22 | reviewed | removal of K&R functions
13-22 | reviewed | realloc size 0
13-22 | reviewed | tag compatibility
13-22 | reviewed | two's complement in the standard
13-22 | reviewed | IEEE floating-point changes
13-23 | reviewed | all types in one place, data models (LP64, LLP64, ILP32)
13-23 | reviewed | storage-class specifiers: the whole group, permitted combinations
13-23 | reviewed | type qualifiers: the whole group, position beside a star
13-99 | reviewed | part project and mixed revision quiz

## Part 14: Data structures
14-01 | reviewed | Big-O
14-01 | reviewed | measuring vs reasoning
14-02 | reviewed | dynamic array
14-02 | reviewed | growth factor
14-03 | reviewed | linked list
14-03 | reviewed | insert, remove, free
14-04 | reviewed | doubly linked lists
14-04 | reviewed | intrusive lists
14-05 | reviewed | stack
14-05 | reviewed | queue
14-06 | reviewed | ring buffer
14-06 | reviewed | full vs empty
14-06 | reviewed | one producer and one consumer
14-07 | reviewed | hash table and collisions
14-07 | reviewed | load factor and resizing
14-08 | reviewed | tree
14-08 | reviewed | binary search tree
14-08 | reviewed | traversal
14-09 | reviewed | balanced tree overview
14-09 | reviewed | heap (priority queue)
14-10 | reviewed | searching: linear and binary
14-10 | reviewed | the overflow bug in the midpoint
14-11 | reviewed | sorting: insertion, merge, quick
14-11 | reviewed | stability
14-12 | reviewed | graph basics
14-12 | reviewed | breadth-first and depth-first search
14-99 | reviewed | part project and mixed revision quiz

## Part 15: System programming basics (Linux)
15-01 | reviewed | system calls and errno
15-01 | reviewed | file descriptors: open, read, write, close
15-02 | reviewed | partial reads
15-02 | reviewed | EINTR
15-02 | reviewed | read_all and write_all
15-03 | reviewed | permissions
15-03 | reviewed | stat
15-03 | reviewed | directories
15-04 | reviewed | processes: fork, exec, wait
15-04 | reviewed | zombies
15-05 | reviewed | pipes
15-05 | reviewed | redirecting with dup2
15-06 | reviewed | sigaction
15-06 | reviewed | async-signal-safe functions
15-07 | reviewed | pthreads
15-07 | reviewed | pthreads vs C11 threads
15-08 | reviewed | mmap
15-08 | reviewed | shared memory
15-09 | reviewed | TCP sockets
15-09 | reviewed | network byte order
15-09 | reviewed | client and server
15-10 | reviewed | UDP sockets
15-10 | reviewed | TCP vs UDP
15-11 | reviewed | select/poll/epoll
15-12 | reviewed | clock_gettime
15-12 | reviewed | termios serial ports
15-13 | reviewed | ioctl
15-13 | reviewed | dlopen
15-14 | reviewed | overview of kernel modules
15-14 | reviewed | drivers
15-14 | reviewed | device tree
15-99 | reviewed | part project and mixed revision quiz

## Part 16: Embedded foundations
16-01 | reviewed | what firmware is
16-01 | reviewed | blinking a simulated LED through a register
16-01 | reviewed | memory-mapped I/O, first look
16-02 | reviewed | microcontroller parts
16-02 | reviewed | clocks
16-02 | reviewed | enabling peripheral clocks
16-03 | reviewed | registers
16-03 | reviewed | memory-mapped I/O
16-03 | reviewed | bit masks
16-03 | reviewed | fixed-width types
16-03 | reviewed | reserved bits
16-04 | reviewed | read-modify-write hazards
16-04 | reviewed | write-1-to-clear
16-04 | reviewed | set/clear registers
16-05 | reviewed | register structs
16-05 | reviewed | why bit-fields are risky here
16-05 | reviewed | endianness on a chip
16-05 | reviewed | CMSIS and vendor headers
16-06 | reviewed | reading datasheets
16-06 | reviewed | simple schematics
16-06 | reviewed | pull-ups
16-06 | reviewed | open-drain
16-06 | reviewed | pin alternate functions
16-07 | reviewed | cross-compiling
16-07 | reviewed | first bare-metal program in QEMU
16-07 | reviewed | ELF files
16-08 | reviewed | startup code (copy .data, zero .bss)
16-08 | reviewed | vector table
16-08 | reviewed | boot process
16-09 | reviewed | linker scripts
16-09 | reviewed | VMA vs LMA
16-09 | reviewed | KEEP
16-09 | reviewed | linker symbols used from C
16-10 | reviewed | GCC attributes (section, weak, alias, used, packed, aligned, noinline, interrupt)
16-10 | reviewed | unaligned access
16-10 | reviewed | running code from RAM
16-11 | reviewed | newlib and newlib-nano
16-11 | reviewed | syscall stubs
16-11 | reviewed | printf without an OS
16-11 | reviewed | semihosting
16-12 | reviewed | ELF/HEX/BIN files
16-12 | reviewed | flashing
16-13 | reviewed | interrupt basics, before timers and DMA
16-13 | reviewed | a first SysTick interrupt
16-13 | reviewed | sharing a flag with main
16-99 | reviewed | part project and mixed revision quiz

## Part 17: Embedded peripherals
17-01 | reviewed | GPIO
17-01 | reviewed | a driver tested against simulated registers
17-02 | reviewed | button debounce
17-03 | reviewed | timers
17-03 | reviewed | prescaler and reload
17-03 | reviewed | timer interrupts
17-04 | reviewed | input capture
17-04 | reviewed | encoder mode
17-05 | reviewed | PWM
17-05 | reviewed | duty cycle and resolution
17-06 | reviewed | RTC
17-06 | reviewed | keeping time without power
17-07 | reviewed | ADC
17-07 | reviewed | DAC
17-07 | reviewed | resolution, sampling and noise
17-08 | reviewed | UART framing
17-08 | reviewed | baud error
17-08 | reviewed | polling driver
17-09 | reviewed | UART with interrupts and a ring buffer
17-09 | reviewed | RS-485 overview
17-10 | reviewed | SPI and its modes
17-10 | reviewed | chip select
17-11 | reviewed | I2C
17-11 | reviewed | clock stretching
17-11 | reviewed | bus recovery
17-12 | reviewed | CAN overview
17-12 | reviewed | frames and arbitration
17-13 | reviewed | DMA
17-13 | reviewed | transfer, half and complete events
17-14 | reviewed | internal flash/EEPROM
17-14 | reviewed | wear and wear levelling
17-15 | reviewed | overviews: I2S
17-15 | reviewed | SDIO
17-15 | reviewed | Ethernet/lwIP
17-15 | reviewed | BLE
17-15 | reviewed | PCIe
17-15 | reviewed | USB
17-99 | reviewed | part project and mixed revision quiz

## Part 18: Embedded software design
18-01 | reviewed | interrupts in full
18-01 | reviewed | interrupt controller (NVIC)
18-01 | reviewed | priorities
18-01 | reviewed | nesting
18-01 | reviewed | tail-chaining
18-02 | reviewed | latency and jitter
18-02 | reviewed | ISR rules
18-02 | reviewed | deferring work
18-03 | reviewed | critical sections
18-03 | reviewed | race conditions
18-03 | reviewed | volatile is not atomic
18-04 | reviewed | memory barriers
18-04 | reviewed | DMA and cache issues
18-04 | reviewed | double buffering
18-05 | reviewed | polling vs interrupt vs DMA
18-05 | reviewed | super loop
18-05 | reviewed | SysTick as a time base
18-06 | reviewed | state machines
18-06 | reviewed | table-driven state machines
18-07 | reviewed | driver layers and HAL
18-07 | reviewed | swapping real and fake hardware
18-08 | reviewed | SVC
18-08 | reviewed | PendSV
18-08 | reviewed | privilege levels
18-08 | reviewed | MSP and PSP
18-09 | reviewed | static allocation
18-09 | reviewed | stack usage
18-10 | reviewed | fixed-point and Q formats
18-10 | reviewed | saturation
18-11 | reviewed | CRC
18-11 | reviewed | bit by bit and by table
18-12 | reviewed | watchdog
18-12 | reviewed | brown-out reset
18-12 | reviewed | low power
18-13 | reviewed | fault handling
18-13 | reviewed | decoding a HardFault
18-14 | reviewed | MPU overview
18-14 | reviewed | box: RISC-V differences
18-99 | reviewed | part project and mixed revision quiz

## Part 19: RTOS and production firmware
19-01 | reviewed | hard vs soft real time
19-01 | reviewed | deadlines
19-01 | reviewed | tasks
19-02 | reviewed | tick and context switch
19-02 | reviewed | switching two tasks with PendSV
19-03 | reviewed | a FreeRTOS example
19-03 | reviewed | task states
19-03 | reviewed | Zephyr mention
19-04 | reviewed | scheduling
19-04 | reviewed | rate-monotonic overview
19-04 | reviewed | worst-case execution time
19-05 | reviewed | RTOS queues
19-05 | reviewed | passing copies vs pointers
19-06 | reviewed | mutex
19-06 | reviewed | semaphore
19-06 | reviewed | RTOS deadlock
19-06 | reviewed | priority inversion
19-07 | reviewed | event groups
19-07 | reviewed | software timers
19-07 | reviewed | ISR-safe calls
19-08 | reviewed | stack overflow checks
19-08 | reviewed | sizing task stacks
19-09 | reviewed | bootloader
19-09 | reviewed | jumping to an application
19-10 | reviewed | firmware update
19-10 | reviewed | A/B images
19-10 | reviewed | rollback
19-11 | reviewed | image signing
19-11 | reviewed | secure boot overview
19-12 | reviewed | JTAG/SWD
19-12 | reviewed | OpenOCD and gdbserver
19-12 | reviewed | logic analyser basics
19-13 | reviewed | MISRA C overview
19-13 | reviewed | rules, deviations and tools
19-99 | reviewed | part project and mixed revision quiz

## Part 20: Good practice
20-01 | reviewed | error handling
20-01 | reviewed | return codes
20-01 | reviewed | cleanup with goto
20-02 | reviewed | clean code
20-02 | reviewed | clang-format
20-02 | reviewed | documentation and Doxygen
20-03 | reviewed | secure code
20-03 | reviewed | CERT C
20-03 | reviewed | Common Weakness Enumeration (CWE)
20-04 | reviewed | mocking hardware
20-04 | reviewed | fakes, stubs and mocks
20-05 | reviewed | hardware-in-the-loop testing
20-05 | reviewed | CI
20-06 | reviewed | profiling and optimisation
20-06 | reviewed | measure first
20-07 | reviewed | reading other people's code
20-07 | reviewed | a map-first method
20-08 | reviewed | what to learn next
20-99 | reviewed | part project and mixed revision quiz

## Final project
21-01 | reviewed | final project: driver, ring buffer, state machine and command line
21-01 | reviewed | built with CMake
21-01 | reviewed | running without real hardware

## Appendices
90-01 | reviewed | glossary
90-02 | reviewed | precedence table
90-03 | reviewed | printf/scanf formats
90-04 | reviewed | library reference
90-05 | reviewed | common errors
90-06 | reviewed | GCC flags
90-07 | reviewed | CMake cheat sheet
90-08 | reviewed | GDB cheat sheet
90-09 | reviewed | bit tricks
