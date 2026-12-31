# Glossary

The most important words of this book, each in one or two sentences. The link leads to the chapter in which the word is explained properly. Words in English texts about C are often used a little differently from place to place. Here, they mean what they mean in this book.

::: tip How to find a word quickly
Press Ctrl+F in your browser (Cmd+F on a Mac), and type the first letters.
:::

## A [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **address** | the number of a place in memory | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| **alignment** | an address must be divisible by a certain number for some types, for example by 4 for an `int` | [Alignment](07-07-alignment.md) |
| **argument** | the value that you pass when you call a function. Inside, it is called parameter | [Writing functions](04-01-writing-functions.md) |
| **arithmetic conversion** | if two different types meet in a calculation, C converts them to a common one first | [Integer conversions](04-08-integer-conversions.md) |
| **array** | several values of the same type, directly beside each other | [Arrays](05-02-arrays.md) |
| **array decay** | in most places, an array turns into the address of its first element | [Arrays versus pointers](06-04-arrays-versus-pointers.md) |
| **assertion** | a statement that must be true. If not, `assert` ends the program | [Small functions and assert](04-04-small-functions-and-assert.md) |
| **atomic** | cannot be interrupted in the middle. Others see it completely or not at all | [Atomics](13-13-atomics.md) |
| **automatic variable** | a normal variable in a function. It lives until its block ends | [Storage durations](04-15-storage-durations.md) |

## B [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **backtrace** | the list of calls that led to the present place: `bt` in GDB | [GDB in depth](12-02-gdb-in-depth.md) |
| **barrier** | an instruction that forces an order between accesses to memory | [Barriers, DMA and cache](18-04-barriers-dma-and-cache.md) |
| **baud rate** | how many signals per second go over a serial line | [UART](17-08-uart.md) |
| **big-endian** | the highest byte of a number stands at the lowest address | [Saving data that travels](09-19-saving-data-that-travels.md) |
| **binary** | to the base 2, with the digits 0 and 1 | [Binary and hex](01-06-binary-and-hex.md) |
| **bit** | a single 0 or 1 | [Binary and hex](01-06-binary-and-hex.md) |
| **bit mask** | a number whose bits choose which bits of another number are meant | [Bitwise basics](04-12-bitwise-basics.md) |
| **bit-field** | a member of a structure with a given number of bits | [Bit-fields](08-07-bit-fields.md) |
| **blocking** | a call that waits until something happens | [Will it meet its deadline?](19-04-will-it-meet-its-deadline.md) |
| **bootloader** | a small program that starts the real one, and can replace it | [Bootloader](19-09-bootloader.md) |
| **bounds** | the limits of an array. Outside of them, reading and writing is undefined | [Arrays](05-02-arrays.md) |
| **brown-out** | the voltage falls for a moment, but not to 0 | [Staying alive](18-12-staying-alive.md) |
| **buffer** | memory in which data waits for a moment | [Buffering](09-17-buffering.md) |
| **buffer overflow** | writing behind the end of a buffer | [Strings](05-05-strings.md) |
| **build** | turning source files into a finished program | [How the build works](09-03-how-the-build-works.md) |
| **bus** | wires over which several parts talk to each other | [SPI](17-10-spi.md) |
| **byte** | 8 bits on all usual computers. C says: at least 8, see `CHAR_BIT` | [Binary and hex](01-06-binary-and-hex.md) |

## C [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **cache** | small, fast memory that keeps copies of what was used last | [Virtual memory and cache](07-08-virtual-memory-and-cache.md) |
| **call stack** | see *stack* | [Recursion](04-05-recursion.md) |
| **callback** | a function that you hand over, so that somebody else calls it | [Function pointers](06-08-function-pointers.md) |
| **cast** | a conversion that you write yourself: `(double)n` | [Integer conversions](04-08-integer-conversions.md) |
| **CI** | continuous integration: a fresh computer builds and tests after each change | [Automatic testing](20-05-automatic-testing.md) |
| **clobber** | a register or the memory that inline assembly changes | [Inline assembly](13-16-inline-assembly.md) |
| **compiler** | translates C into machine code | [How computers run programs](01-04-how-computers-run-programs.md) |
| **compound literal** | a value of a structure or array, written in place: `(struct point){1, 2}` | [Clean initialising and names](08-03-clean-initialising-and-names.md) |
| **const** | you promise not to change something through this name | [Const correctness](06-05-const-correctness.md) |
| **constant expression** | an expression that must be calculated while compiling, for example behind `case`. In C17, a `const` variable does not count | [Values and constants](04-11-values-and-constants.md) |
| **context switch** | the processor stops one task, and goes on with another one | [Build a tiny scheduler](19-02-build-a-tiny-scheduler.md) |
| **core dump** | a file with the memory of a crashed program | [After the crash](12-03-after-the-crash.md) |
| **coverage** | which lines or branches were run by a test | [Coverage and fuzzing](12-06-coverage-and-fuzzing.md) |
| **CRC** | a check number that notices accidental changes | [CRC](18-11-crc.md) |
| **critical section** | lines during which nobody may come in between | [Interrupt basics](16-13-interrupt-basics.md) |
| **cross compiler** | runs on one kind of computer, and produces code for another one | [Cross compiling](16-07-cross-compiling.md) |

## D [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **dangling pointer** | points to memory that does not exist any more | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| **data race** | two threads use the same memory at the same time without a lock or an atomic type, and at least one writes. Undefined | [Threads](13-11-threads.md) |
| **data sheet** | the manual of a chip or part | [Datasheets and pins](16-06-datasheets-and-pins.md) |
| **deadlock** | two wait for each other for ever | [Threads working together](13-12-threads-working-together.md) |
| **debouncing** | waiting until a button has stopped trembling | [Button debounce](17-02-button-debounce.md) |
| **declaration** | tells the compiler name and type | [Sharing names between files](09-09-sharing-names-between-files.md) |
| **definition** | also creates the thing: the memory of a variable, or the body of a function | [Sharing names between files](09-09-sharing-names-between-files.md) |
| **dereference** | following a pointer to its target: `*p` | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| **designated initialiser** | setting a member by its name: `{.x = 1}` | [Clean initialising and names](08-03-clean-initialising-and-names.md) |
| **DMA** | direct memory access: hardware that copies data without the processor | [DMA](17-13-dma.md) |
| **driver** | the part of a program that knows how to talk to a certain piece of hardware | [GPIO](17-01-gpio.md) |
| **duty cycle** | the share of the time in which a signal is on | [PWM](17-05-pwm.md) |
| **dynamic memory** | memory that you ask for while the program is running: `malloc` | [Dynamic memory](07-02-dynamic-memory.md) |

## E [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **EEPROM** | memory that keeps its content without power, and can be changed byte by byte | [Flash and EEPROM](17-14-flash-and-eeprom.md) |
| **ELF** | the format of programs and object files on Linux and for most chips | [Loading a program](09-05-loading-a-program.md) |
| **emulator** | a program that plays another computer, for example QEMU | [Blink a simulated LED](16-01-blink-a-simulated-led.md) |
| **endianness** | the order of the bytes of a number in memory | [Saving data that travels](09-19-saving-data-that-travels.md) |
| **endless loop** | a loop that never ends | [Repeating with while](03-05-repeating-with-while.md) |
| **enumeration** | a type with names for whole numbers: `enum` | [Enums and flags](08-04-enums-and-flags.md) |
| **environment variable** | a name with a text that a program gets from its parent, such as `PATH` | [Arguments and environment](09-20-arguments-and-environment.md) |
| **EOF** | a negative value that means "there is nothing more" | [Reading and writing files](09-16-reading-and-writing-files.md) |
| **errno** | the place where library functions store the reason for a failure | [errno and reporting errors](09-15-errno-and-reporting-errors.md) |
| **exit status** | the number that a program returns to its caller. 0 means success | [Ending a program](10-08-ending-a-program.md) |
| **expression** | something that has a value: `a + 1` | [Order in expressions](04-10-order-in-expressions.md) |

## F [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **fake** | a simple stand-in for a real part, for tests | [Mocking hardware](20-04-mocking-hardware.md) |
| **file descriptor** | a small number that stands for an open file in Linux | [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md) |
| **fixed point** | numbers with a fraction, stored as whole numbers in small units | [Fixed point](18-10-fixed-point.md) |
| **flag** | a bit or variable that says yes or no | [Bitwise basics](04-12-bitwise-basics.md) |
| **flash** | memory for programs. It keeps its content, and is erased in large pieces | [Flash and EEPROM](17-14-flash-and-eeprom.md) |
| **floating point** | numbers with a fraction and a movable point: `double` | [How floating point works](04-13-how-floating-point-works.md) |
| **format specifier** | the part with `%` in a format string | [Printing with printf](02-03-printing-with-printf.md) |
| **fragmentation** | there is enough free memory, but in pieces that are too small | [How a heap works](07-06-how-a-heap-works.md) |
| **freestanding** | C without an operating system and with only a small library | [A small C library](16-11-a-small-c-library.md) |
| **function pointer** | holds the address of a function | [Function pointers](06-08-function-pointers.md) |
| **fuzzing** | feeding a program with random and strange inputs | [Coverage and fuzzing](12-06-coverage-and-fuzzing.md) |

## G [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **garbage value** | what happens to stand in memory that was never set | [Variables and int](02-01-variables-and-int.md) |
| **GDB** | the GNU debugger | [GDB in depth](12-02-gdb-in-depth.md) |
| **generic selection** | choosing an expression by a type: `_Generic` | [Compatible types and _Generic](13-05-compatible-types-and-generic.md) |
| **global variable** | lives outside of all functions, for the whole time of the program | [Scope and lifetime](04-03-scope-and-lifetime.md) |
| **GPIO** | a pin that the program can read or switch | [GPIO](17-01-gpio.md) |
| **guard clause** | a special case at the beginning of a function that ends with `return` | [Clean code and documentation](20-02-clean-code-and-documentation.md) |

## H [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **handler** | a function that is called when something happens | [Interrupt basics](16-13-interrupt-basics.md) |
| **HardFault** | the exception of a Cortex-M for errors that nobody else handles | [Decoding a HardFault](18-13-decoding-a-hardfault.md) |
| **hash** | a short number calculated from longer data | [Hash table](14-07-hash-table.md) |
| **header file** | contains declarations for several source files | [Header files](09-07-header-files.md) |
| **heap (memory)** | the area from which `malloc` takes its memory | [How a heap works](07-06-how-a-heap-works.md) |
| **heap (tree)** | a tree in an array with the smallest or largest at the top | [Balanced trees and heaps](14-09-balanced-trees-and-heaps.md) |
| **hexadecimal** | to the base 16, with the digits 0 to f | [Binary and hex](01-06-binary-and-hex.md) |
| **hosted** | C with an operating system and the complete library | [Map of the library](10-01-map-of-the-library.md) |

## I [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **I2C** | a bus with two wires for many slow parts | [I2C](17-11-i2c.md) |
| **implementation-defined** | each compiler may choose, but must document it | [When C makes no promise](02-08-when-c-makes-no-promise.md) |
| **include guard** | prevents a header from being read twice | [Header files](09-07-header-files.md) |
| **index** | the number of an element, beginning with 0 | [Arrays](05-02-arrays.md) |
| **inline** | a function whose code may be put directly into the caller | [Inline functions](09-06-inline-functions.md) |
| **integer promotion** | types smaller than `int` become `int` before calculating | [Integer conversions](04-08-integer-conversions.md) |
| **interrupt** | hardware makes the processor call a function at once | [Interrupt basics](16-13-interrupt-basics.md) |
| **ISR** | interrupt service routine, another word for interrupt handler | [Events, timers and ISR-safe calls](19-07-events-timers-and-isr-safe-calls.md) |
| **iteration** | one round of a loop | [Repeating with while](03-05-repeating-with-while.md) |

## J [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **jitter** | how much a moment varies that should be regular | [Fast and safe handlers](18-02-fast-and-safe-handlers.md) |

## K [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **kernel** | the core of an operating system | [Inside the kernel](15-14-inside-the-kernel.md) |

## L [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **latency** | the time between an event and the reaction | [Fast and safe handlers](18-02-fast-and-safe-handlers.md) |
| **leak** | memory that was never given back | [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) |
| **library** | finished functions for use by other programs | [Making libraries](09-14-making-libraries.md) |
| **lifetime** | the time during which a variable or a block of memory exists | [Scope and lifetime](04-03-scope-and-lifetime.md) |
| **linkage** | whether a name means the same thing in several files | [Sharing names between files](09-09-sharing-names-between-files.md) |
| **linked list** | elements that each know the next one | [Linked list](14-03-linked-list.md) |
| **linker** | joins object files into a program | [Symbols and linking](09-04-symbols-and-linking.md) |
| **linker script** | says what goes where in the memory of a chip | [Linker scripts](16-09-linker-scripts.md) |
| **literal** | a value written directly in the source: `42`, `"abc"` | [Integer types and limits](04-06-integer-types-and-limits.md) |
| **little-endian** | the lowest byte of a number stands at the lowest address. Usual on PCs and Cortex-M | [Saving data that travels](09-19-saving-data-that-travels.md) |
| **lvalue** | an expression that stands for a place in memory | [Values and constants](04-11-values-and-constants.md) |

## M [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **macro** | a replacement in the text before compiling: `#define` | [Macros](09-10-macros.md) |
| **magic number** | a number in the source whose meaning nobody can see | [Values and constants](04-11-values-and-constants.md) |
| **main** | the function with which a program begins | [Your first program](01-01-your-first-program.md) |
| **memory-mapped** | hardware that is reached through normal addresses | [Blink a simulated LED](16-01-blink-a-simulated-led.md) |
| **MISRA C** | rules for C in devices on which lives depend | [MISRA C](19-13-misra-c.md) |
| **mock** | a stand-in that checks which calls come, and in which order | [Mocking hardware](20-04-mocking-hardware.md) |
| **module** | a source file with its header and one task | [Designing modules](09-13-designing-modules.md) |
| **MPU** | hardware that forbids accesses to certain memory areas | [MPU and RISC-V](18-14-mpu-and-risc-v.md) |
| **mutex** | a lock that only one can have at a time | [Threads working together](13-12-threads-working-together.md) |

## N [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **NaN** | "not a number": the result of 0.0 / 0.0, for example | [Strange floating point values](04-14-strange-floating-point-values.md) |
| **null character** | the `'\0'` at the end of a string | [Strings](05-05-strings.md) |
| **null pointer** | points to nothing. Following it is undefined | [Addresses and pointers](06-01-addresses-and-pointers.md) |

## O [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **object** | a piece of memory that holds a value | [Storage durations](04-15-storage-durations.md) |
| **object file** | the result of compiling a single source file: `.o` | [How the build works](09-03-how-the-build-works.md) |
| **off-by-one** | a mistake by exactly one, often at the end of a loop | [Counting with for](03-06-counting-with-for.md) |
| **opaque type** | a structure whose members are hidden from its users | [Hiding the details](08-08-hiding-the-details.md) |
| **operand** | what an operator works on | [Arithmetic](02-04-arithmetic.md) |
| **optimiser** | the part of the compiler that makes programs faster or smaller | [What the optimiser may do](09-02-what-the-optimiser-may-do.md) |
| **overflow** | a result does not fit into its type. Undefined for signed numbers | [Integer types and limits](04-06-integer-types-and-limits.md) |
| **ownership** | who has to give back a block of memory | [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) |

## P [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **padding** | unused bytes in a structure, for the alignment | [Struct layout](08-06-struct-layout.md) |
| **parameter** | the variable in a function that receives the argument | [Writing functions](04-01-writing-functions.md) |
| **peripheral** | a part of a chip beside the processor: timer, UART, pins | [Inside a microcontroller](16-02-inside-a-microcontroller.md) |
| **pipe** | connects the output of one program with the input of another one | [Pipes](15-05-pipes.md) |
| **pointer** | a variable that holds an address | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| **pointer arithmetic** | `p + 1` is the next element, and not the next byte | [Pointer arithmetic](06-03-pointer-arithmetic.md) |
| **polling** | asking again and again whether something has happened | [Polling, interrupts or DMA?](18-05-polling-interrupts-or-dma.md) |
| **portable** | works on other computers and compilers, too | [Portability](13-01-portability.md) |
| **POSIX** | a standard for Unix systems, beyond the C standard | [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md) |
| **precedence** | which operator is grouped first | [Arithmetic](02-04-arithmetic.md) |
| **preprocessor** | works on lines with `#` before the real compiler | [Macros](09-10-macros.md) |
| **priority inversion** | a less important task holds up a more important one | [Locks and priority inversion](19-06-locks-and-priority-inversion.md) |
| **process** | a running program with its own memory | [Processes](15-04-processes.md) |
| **profiler** | shows where a program spends its time | [Profiling and optimising](20-06-profiling-and-optimising.md) |
| **prototype** | a declaration of a function with its parameters | [Prototypes and copies](04-02-prototypes-and-copies.md) |
| **PWM** | switching on and off quickly, to get something in between | [PWM](17-05-pwm.md) |

## Q [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **queue** | what was put in first comes out first | [Stacks and queues](14-05-stacks-and-queues.md) |

## R [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **race condition** | the result depends on who is faster | [Sharing data with interrupts](18-03-sharing-data-with-interrupts.md) |
| **real time** | a right answer that comes too late is wrong | [What real time means](19-01-what-real-time-means.md) |
| **recursion** | a function calls itself | [Recursion](04-05-recursion.md) |
| **refactoring** | improving the form without changing the behaviour | [Clean code and documentation](20-02-clean-code-and-documentation.md) |
| **register (hardware)** | a place in a peripheral with which one controls it | [Registers and bit masks](16-03-registers-and-bit-masks.md) |
| **register (processor)** | one of the few very fast places inside the processor | [Reading assembly](13-15-reading-assembly.md) |
| **relocation** | the linker puts the real addresses into the code | [Symbols and linking](09-04-symbols-and-linking.md) |
| **reset** | the chip begins from the start | [Startup code](16-08-startup-code.md) |
| **restrict** | you promise: what is changed through this pointer is not reached in any other way meanwhile | [Restrict and inline rules](13-08-restrict-and-inline-rules.md) |
| **return value** | what a function gives back | [Writing functions](04-01-writing-functions.md) |
| **ring buffer** | an array whose end is connected to its beginning | [Ring buffer](14-06-ring-buffer.md) |
| **RTOS** | a small operating system for tasks with deadlines | [First FreeRTOS program](19-03-first-freertos-program.md) |

## S [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **sanitizer** | instructions built in by the compiler that find mistakes while running | [Find your crash](05-01-find-your-crash.md) |
| **scheduler** | decides which task runs next | [Build a tiny scheduler](19-02-build-a-tiny-scheduler.md) |
| **scope** | the part of the source in which a name is known | [Scope and lifetime](04-03-scope-and-lifetime.md) |
| **segmentation fault** | the operating system stops a program because of a forbidden access | [Find your crash](05-01-find-your-crash.md) |
| **semaphore** | a counter for free places or events, on which tasks can wait | [Locks and priority inversion](19-06-locks-and-priority-inversion.md) |
| **sequence point** | a point at which all earlier side effects are finished | [Order in expressions](04-10-order-in-expressions.md) |
| **shadowing** | an inner variable hides an outer one with the same name | [Scope and lifetime](04-03-scope-and-lifetime.md) |
| **shell** | the program that reads your commands in the terminal | [The terminal](01-03-the-terminal.md) |
| **side effect** | everything that an expression does besides having a value | [Order in expressions](04-10-order-in-expressions.md) |
| **signal** | a short message of the system to a process, for example Ctrl+C | [Signals](13-09-signals.md) |
| **signed** | can be negative | [Integer types and limits](04-06-integer-types-and-limits.md) |
| **size_t** | the unsigned type for sizes | [Integer types and limits](04-06-integer-types-and-limits.md) |
| **socket** | the end of a network connection in a program | [TCP sockets](15-09-tcp-sockets.md) |
| **SPI** | a fast bus with a clock and a line for each direction | [SPI](17-10-spi.md) |
| **stack (memory)** | the area for local variables and return addresses | [The stack up close](07-05-the-stack-up-close.md) |
| **stack (structure)** | what was put in last comes out first | [Stacks and queues](14-05-stacks-and-queues.md) |
| **stack overflow** | the stack is full, mostly because of recursion or large arrays | [The stack up close](07-05-the-stack-up-close.md) |
| **startup code** | what runs on a chip before `main` | [Startup code](16-08-startup-code.md) |
| **state machine** | a program that is always in exactly one of a few states | [State machines](18-06-state-machines.md) |
| **statement** | one step of a program, mostly ending with `;` | [Your first program](01-01-your-first-program.md) |
| **static (in a function)** | the variable keeps its value between calls | [Storage durations](04-15-storage-durations.md) |
| **static (outside)** | the name is only known in this file | [Sharing names between files](09-09-sharing-names-between-files.md) |
| **static analysis** | a tool looks for mistakes without running the program | [Static analysis](12-07-static-analysis.md) |
| **stdin, stdout, stderr** | input, output and error output of a program | [Arguments and environment](09-20-arguments-and-environment.md) |
| **storage duration** | how long an object exists: automatic, static, allocated, thread | [Storage durations](04-15-storage-durations.md) |
| **strict aliasing** | memory may only be read with a type that fits | [Strict aliasing](13-04-strict-aliasing.md) |
| **string** | characters in an array that end with `'\0'` | [Strings](05-05-strings.md) |
| **string literal** | a text in quotation marks. It must not be changed | [Arrays versus pointers](06-04-arrays-versus-pointers.md) |
| **structure** | several values with names, together in one type: `struct` | [Structs](08-01-structs.md) |
| **stub** | a stand-in with fixed answers | [Mocking hardware](20-04-mocking-hardware.md) |
| **symbol** | the name of a function or variable for the linker | [Symbols and linking](09-04-symbols-and-linking.md) |
| **system call** | a request to the kernel | [System calls and file descriptors](15-01-system-calls-and-file-descriptors.md) |

## T [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **tagged union** | a union together with a member that says what is in it | [Unions](08-05-unions.md) |
| **task** | a part of a program that an RTOS runs on its own | [First FreeRTOS program](19-03-first-freertos-program.md) |
| **thread** | one of several flows through the same program | [Threads](13-11-threads.md) |
| **toolchain** | compiler, linker and helpers that belong together | [Cross compiling](16-07-cross-compiling.md) |
| **truncation** | cutting off, for example the fraction or the upper bits | [Integer conversions](04-08-integer-conversions.md) |
| **two's complement** | how negative whole numbers are stored | [How integers are stored](04-07-how-integers-are-stored.md) |
| **typedef** | a new name for a type | [Clean initialising and names](08-03-clean-initialising-and-names.md) |

## U [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **UART** | a serial connection with one wire for each direction | [UART](17-08-uart.md) |
| **undefined behaviour** | C promises nothing at all, not even a crash | [When C makes no promise](02-08-when-c-makes-no-promise.md) |
| **union** | several members in the same place, of which one is valid | [Unions](08-05-unions.md) |
| **unit test** | a small program that checks a single part | [Unit testing](12-05-unit-testing.md) |
| **unsigned** | cannot be negative. An overflow begins again at 0 | [Integer types and limits](04-06-integer-types-and-limits.md) |
| **unspecified behaviour** | one of several ways, and nobody has to say which | [When C makes no promise](02-08-when-c-makes-no-promise.md) |
| **UTF-8** | a way to store all characters of the world in bytes | [Unicode and UTF-8](06-14-unicode-and-utf-8.md) |

## V [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **Valgrind** | a tool that watches every access to the memory | [Ownership and memory bugs](07-04-ownership-and-memory-bugs.md) |
| **variadic function** | takes any number of arguments, like `printf` | [Variadic functions](10-10-variadic-functions.md) |
| **vector table** | the list of handler addresses at the beginning of the flash | [Startup code](16-08-startup-code.md) |
| **virtual memory** | each process sees its own addresses | [Virtual memory and cache](07-08-virtual-memory-and-cache.md) |
| **VLA** | variable length array: its size is known only while running | [Grids](05-04-grids.md) |
| **void** | "nothing": no value, no parameters | [Writing functions](04-01-writing-functions.md) |
| **void pointer** | an address without a type | [Void pointers](06-09-void-pointers.md) |
| **volatile** | this memory can change by itself, or matters outside of the program | [Volatile](13-07-volatile.md) |

## W [Core]

| Word | Meaning | Chapter |
|---|---|---|
| **warning** | the compiler accepts it, but has doubts. Take it seriously | [Reading error messages](01-05-reading-error-messages.md) |
| **watchdog** | hardware that restarts the chip if the program does not report | [Staying alive](18-12-staying-alive.md) |
| **wear levelling** | spreading writes, so that no place of a flash wears out | [Flash and EEPROM](17-14-flash-and-eeprom.md) |
| **white space** | spaces, tabs and new lines | [Reading input with scanf](03-03-reading-input-with-scanf.md) |
| **word** | the natural size of a processor, 32 bits on a Cortex-M | [Inside a microcontroller](16-02-inside-a-microcontroller.md) |

## Four words that are often mixed up [Core]

| Word | The compiler or program ... | Example |
|---|---|---|
| **undefined** | may do anything. The program is wrong | `a[10]` in an array of 10 |
| **unspecified** | does one of a few allowed things, and nobody says which | the order in which arguments are evaluated |
| **implementation-defined** | does what its manual says | the size of `int` |
| **locale-specific** | depends on the country and language that were set | the decimal point |

And four more, about names:

| Word | Question that it answers |
|---|---|
| **scope** | where in the source can I use this name? |
| **lifetime** | when does the thing behind it exist? |
| **linkage** | do two files mean the same thing with this name? |
| **storage duration** | which kind of lifetime: automatic, static, allocated or thread? |
