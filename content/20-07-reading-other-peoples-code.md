# Reading other people's code

It is your first day in a new company. Their device shows the temperature that a server sends. Now a customer has a new server, and the device rejects its messages. A colleague gives you one of the rejected messages, and says: "It must be somewhere in the JSON library."

```text
{"temp": .5}
```

The library has nearly 1,900 lines. You have never seen it. You have never written anything with JSON either. Your boss would like to know by noon: is it our mistake, or that of the server?

Many people now open the file, begin at line 1, and read. After an hour, they are at line 400. There, the file is still busy with special characters in texts. They have learned a lot, but not what they wanted to know.

In this chapter, you will find it in about ten commands, in a real library that runs in real devices. And you will read less than a hundred lines.

::: goals
- Begin with a question, and not with line 1
- Draw a map of a strange project before you read any function
- Follow one path with the debugger
- Read a single function slowly, and test whether you have understood it
- Make a first small change without breaking anything
:::

(The library is called *coreJSON*. It comes with the FreeRTOS download from [First FreeRTOS program](19-03-first-freertos-program.md), in the folder beside the kernel. JSON is a way to write data as text. An **object** stands in `{}` and has pairs of a name and a value, for example `{"name": 5}`. An **array** stands in `[]` and has only values: `[1, 2, 3]`. In the consoles below, `coreJSON` is this folder. To try it yourself, go into the folder `FreeRTOS-LTS/FreeRTOS` first.)

## Why reading is so different [Core]

You have learned to *write* C. Reading C that others have written is another skill, and most programmers use it more often. When you write, you know the plan, and the lines follow from it. When you read, you see only the lines, and have to guess the plan.

That is why one cannot read a program like a novel. It has no beginning and no end. It is more like a city: nobody learns a city by walking through all streets in alphabetical order.

::: mental-model Arriving in a strange city
You arrive at the station, and want to get to a certain museum. First you look at a **map**: where am I, where is the museum, what are the large streets? Then you walk **one way**, and look only at what lies on it. In front of the museum, you look at the building closely.

After a few such walks, you know the city, although you have never seen most of its streets. That is normal. People who have lived there for twenty years do not know them all either.

**Where this breaks down:** a city map is drawn by somebody whose job it is. For a program, there is often none, or it is ten years old. So you draw it yourself, and correct it on the way.
:::

So before the first step, there is a question, and after the last one an experiment. In between are five steps, from far away to close up:

```flow alt="First a question. Then look from outside: README, folders, sizes. Then let it run. Then draw the map: public functions and who calls whom. Then follow one path. Then read one function closely. Then check with an experiment."
A question -> Look from outside -> Let it run -> Draw a map -> Follow ONE path -> Read one function -> Prove it with an experiment
```

## Step 1: from outside [Core]

First, the question, written down: *why is `{"temp": .5}` rejected, and is this right?* Everything that does not help to answer it, you may ignore.

Then a look at the whole project. What is there? How large is it?

```console needs="FreeRTOS" setup="ln -s $FREERTOS/../coreJSON coreJSON"
$ ls coreJSON
CHANGELOG.md	MISRA.md     cspell.config.yaml	  loop_invariants.patch	 test
CMakeLists.txt	README.md    docs		  manifest.yml		 tools
LICENSE		SECURITY.md  jsonFilePaths.cmake  source
$ head -n 9 coreJSON/README.md
## coreJSON Library

**[API Documentation Pages for current and previous releases of this library can be found here](https://freertos.github.io/coreJSON/)**

This repository contains the coreJSON library, a parser that strictly enforces
the ECMA-404 JSON standard and is suitable for low memory footprint embedded
devices. The coreJSON library is distributed under the
[MIT Open Source License](LICENSE).
$ wc -l coreJSON/source/*.c coreJSON/source/include/*.h coreJSON/test/unit-test/*.c
  1889 coreJSON/source/core_json.c
   359 coreJSON/source/include/core_json.h
  1919 coreJSON/test/unit-test/core_json_utest.c
  4167 total
```

This took one minute, and you know a lot already:

- It is a *parser*: a program that takes text apart, and says whether it is built correctly. It follows a standard with the name ECMA-404. This will be important for the question "is it right?".
- There is only one source file, one header, and one large file with tests.
- There is a `CHANGELOG.md`: what was changed when. `MISRA.md` lists the deviations from the rules, as you know it from [MISRA C](19-13-misra-c.md).

In a large project, this look is even more useful. Which folder is the largest? What is called `third_party`, `vendor` or `generated`? The first two are libraries by others, and the third was written by a program. Leave them out at first. And what does the build file say? The list of source files in `CMakeLists.txt` or in the `Makefile` is often the best table of contents.

## Step 2: let it run [Core]

Never read code that you cannot run. As long as you only read, every idea remains a guess. As soon as it runs, you can ask it.

The README contains an example (look at it with `less coreJSON/README.md`). It calls `JSON_Validate( buffer, bufferLength )` first of all, and explains: this checks whether the text is valid JSON. This is exactly what we need. So we make the smallest program that shows our problem:

```c file=try.c part
#include <stdio.h>
#include <string.h>

#include "core_json.h"

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        printf("%d  %s\n", JSON_Validate(argv[i], strlen(argv[i])), argv[i]);
    }
    return 0;
}
```

```console needs="FreeRTOS" continue
$ gcc -std=c17 -Wall -Wextra -g -I coreJSON/source/include try.c \
>     coreJSON/source/core_json.c -o try
$ ./try '{"temp": 21.5}' '{"temp": .5}'
1  {"temp": 21.5}
2  {"temp": .5}
$ grep -B 1 -A 3 'JSONPartial = 0' coreJSON/source/include/core_json.h
{
    JSONPartial = 0,      /**< @brief JSON document is valid so far but incomplete. */
    JSONSuccess,          /**< @brief JSON document is valid and complete. */
    JSONIllegalDocument,  /**< @brief JSON document is invalid or malformed. */
    JSONMaxDepthExceeded, /**< @brief JSON document has nesting that exceeds JSON_MAX_DEPTH. */
```

This is a large step forward. The problem can be repeated on your desk, without the device and without the server. And the header says what the 2 means: `JSONPartial` is 0, `JSONSuccess` 1, `JSONIllegalDocument` 2.

Now play with it a little. What is different about this message? Change one thing at a time:

```console needs="FreeRTOS" continue
$ ./try '{"temp": 0.5}' '{"temp": 5}' '{"temp": -5}' '{"temp": .5}' '{"temp": 05}'
1  {"temp": 0.5}
1  {"temp": 5}
1  {"temp": -5}
2  {"temp": .5}
2  {"temp": 05}
```

With `0.5`, it works. So the reason is not the name, not the brackets and not the point. It is the missing 0 *in front of* the point. (And `05` is also rejected. So the beginning of a number seems to have rules of its own. Remember this.) In three minutes, the question has become much smaller: *where does the library decide how a number must begin?*

## Step 3: the map [Core]

Now we look at the source for the first time, but not at its content. A map of a C program has two parts: what can be called from outside, and who calls whom inside.

The first part is in the header:

```console needs="FreeRTOS" continue
$ grep -E '^[A-Za-z_]+ JSON_[A-Za-z]+\(' coreJSON/source/include/core_json.h
JSONStatus_t JSON_Validate( const char * buf,
JSONStatus_t JSON_SearchT( char * buf,
JSONStatus_t JSON_SearchConst( const char * buf,
JSONStatus_t JSON_Iterate( const char * buf,
```

Four functions, and you know the first one already. For the second part, we list the functions of the source file. Here, all of them begin in the first column, and those that are only used inside of the file with `static`. So `grep` is enough. (`cut -c 1-62` cuts off the end of long lines.)

```console needs="FreeRTOS" continue
$ grep -n '^static .*(' coreJSON/source/core_json.c | cut -c 1-62
73:static void skipSpace( const char * buf,
100:static size_t countHighBits( uint8_t c )
131:static bool shortestUTF8( size_t length,
189:static bool skipUTF8MultiByte( const char * buf,
253:static bool skipUTF8( const char * buf,
285:static uint8_t hexToInt( char c )
325:static bool skipOneHexEscape( const char * buf,
386:static bool skipHexEscape( const char * buf,
436:static bool skipEscape( const char * buf,
492:static bool skipString( const char * buf,
557:static bool strnEq( const char * a,
588:static bool skipLiteral( const char * buf,
622:static bool skipAnyLiteral( const char * buf,
667:static bool skipDigits( const char * buf,
723:static void skipDecimals( const char * buf,
751:static void skipExponent( const char * buf,
787:static bool skipNumber( const char * buf,
843:static bool skipAnyScalar( const char * buf,
883:static bool skipSpaceAndComma( const char * buf,
919:static bool skipArrayScalars( const char * buf,
972:static bool skipObjectScalars( const char * buf,
1038:static bool skipScalars( const char * buf,
1098:static JSONStatus_t skipCollection( const char * buf,
1259:static bool nextValue( const char * buf,
1314:static bool nextKeyValuePair( const char * buf,
1387:static bool objectSearch( const char * buf,
1455:static bool arraySearch( const char * buf,
1525:static bool skipQueryPart( const char * buf,
1572:static JSONStatus_t multiSearch( const char * buf,
1656:static JSONTypes_t getType( char c )
1781:static JSONStatus_t iterate( const char * buf,
```

*Read this list like a table of contents.* You will notice several things without having read a single function:

- Nearly everything is called `skip...`. So this is the idea of the whole library: it walks through the text, and each function *skips* one thing: a space, a word, a digit.
- The functions go from small to large: digits, then decimals and exponent, then the number, then "any scalar", then "collection". In C, a function must be known before it is used. Without prototypes, this means: defined further up. So in many files, the plan is at the *bottom*, and the details are at the top. (A **scalar** is a single value such as a number or a text. A *collection* is what stands in `{}` or `[]`.)
- There is one with the name `skipNumber`. We want to go there.

What is still missing are the arrows: who calls whom? You could search for them one by one, with `grep -n 'skipNumber(' ...`. Then you see in which function the call stands, search for that one, and so on. But there is a faster way: let the program show you. This is the next step. This is what the map looks like afterwards, on paper:

```flow tree alt="JSON_Validate calls skipCollection, which calls skipScalars, which calls skipObjectScalars, which calls skipAnyScalar. That calls skipNumber, which calls skipDigits, skipDecimals and skipExponent."
JSON_Validate -> skipCollection -> skipScalars -> skipObjectScalars -> skipAnyScalar -> skipNumber
skipNumber -> skipDigits
skipNumber -> skipDecimals
skipNumber -> skipExponent
```

It is not complete, and it should not be. It shows only the streets that lead to our museum.

## Step 4: follow one path [Core]

Set a breakpoint where you want to go, run your example, and ask the debugger: *how did we get here?* This is `bt`, the backtrace. (You can also type `gdb --args ./try '{"temp": .5}'`, and then `break`, `run` and `bt` one after the other. Here, all of it is in one command, and what stands behind the first `|` only shortens the output.)

```console needs="FreeRTOS" continue match="skipNumber[\s\S]*skipAnyScalar[\s\S]*skipObjectScalars[\s\S]*JSON_Validate"
$ gdb -q -batch -ex 'break skipNumber if *start > 0' -ex run -ex bt \
>     --args ./try '{"temp": .5}' | grep '^#' | sed 's/0x[0-9a-f]* in //' | cut -d' ' -f 1-3
#0  skipNumber
#1  skipAnyScalar
#2  skipObjectScalars
#3  skipScalars
#4  skipCollection
#5  JSON_Validate
#6  main
```

(The condition `if *start > 0` has a reason. Without it, GDB stops earlier: the library first tries whether the whole text is a single number. This is not the case that interests us. `*start` is the place in the text, so we wait until it is no longer at the very beginning.)

There is the whole path, from `main` down to `skipNumber`. Six functions of the library, out of more than thirty. Those that do not lie on this path do not matter for our question, or only as helpers of `skipNumber`.

Your editor can help with the map, too. In VS Code, a click with the right mouse button on a name offers "Go to Definition" and "Find All References".

```quiz
Q: You want to find out why a program with 50,000 lines prints the wrong date. Where do you begin?
- [ ] With `main`, and then line by line until the date is printed :: You would be on your way for weeks.
- [x] With an example that shows it, and a breakpoint there :: Yes. Then follow the path backwards.
- [ ] With the largest file :: Its size says nothing about your question.
why: The question decides what you read, and not the order of the files.
```

## Step 5: read one function [Core]

Only now do we really read. One function, and slowly:

```console needs="FreeRTOS" continue
$ sed -n '/beyond a number/,/^}/p' coreJSON/source/core_json.c
 * @brief Advance buffer index beyond a number.
 *
 * @param[in] buf  The buffer to parse.
 * @param[in,out] start  The index at which to begin.
 * @param[in] max  The size of the buffer.
 *
 * @return true if a valid number was present;
 * false otherwise.
 */
static bool skipNumber( const char * buf,
                        size_t * start,
                        size_t max )
{
    bool ret = false;
    size_t i = 0U;

    coreJSON_ASSERT( ( buf != NULL ) && ( start != NULL ) && ( max > 0U ) );

    i = *start;

    if( ( i < max ) && ( buf[ i ] == '-' ) )
    {
        i++;
    }

    if( i < max )
    {
        /* JSON disallows superfluous leading zeroes, so an
         * initial zero must either be alone, or followed by
         * a decimal or exponent.
         *
         * Should there be a digit after the zero, that digit
         * will not be skipped by this function, and later parsing
         * will judge this an illegal document. */
        if( buf[ i ] == '0' )
        {
            ret = true;
            i++;
        }
        else
        {
            ret = skipDigits( buf, &i, max, NULL );
        }
    }

    if( ret == true )
    {
        skipDecimals( buf, &i, max );
        skipExponent( buf, &i, max );
        *start = i;
    }

    return ret;
}
```

A strange style: spaces inside of all parentheses, a comparison with `true`, a single `return`. Do not let this distract you. Every project has its dialect, and after a day, you will not see it any more.

How do you read such a function? Not from top to bottom, but in this order:

1. **The comment above it, and the signature** (the line with the name and the parameters). What comes in, and what goes out? Here: the text `buf`, its size `max`, and a pointer `start` to the place in the text. The function moves this place forwards, and returns whether there was a number.
2. **The end.** What makes it successful? `*start = i` happens only if `ret` is true.
3. **The normal case.** Play it through with `21.5`: no minus. The first character is not `0`, so `skipDigits` skips `21`. Then `skipDecimals` skips `.5`. Good.
4. **Then our case**, `.5`: no minus. Not a `0`. So `skipDigits` is called, and the first character that it sees is `.`. This is not a digit. Its comment says: "true if a digit was present; false otherwise". So it returns false. `ret` is false, `*start` stays where it is, and the number is not accepted.

This is the place. The library wants at least one digit in front of the point.

For the experiment later on, we need its two helpers as well. Now we look at only the essential lines:

```console needs="FreeRTOS" continue
$ sed -n '/^static void skipDecimals/,/^}/p' coreJSON/source/core_json.c | tail -n 12
    i = *start;

    if( ( i < max ) && ( buf[ i ] == '.' ) )
    {
        i++;

        if( skipDigits( buf, &i, max, NULL ) == true )
        {
            *start = i;
        }
    }
}
```

After a point, there must be at least one digit. Otherwise `*start` stays *in front of* the point, as if it had never been looked at. `skipExponent` does the same with an `e`.

::: tip Read with a pencil
Write real values beside the variables, line by line, as in a [step-through](01-07-how-to-think-through-a-problem.md). Your head can hold about four things at once. The fifth one pushes out the first. Paper does not forget.
:::

### Is it right?

The code *does* reject it. *Should* it? The code can never answer this question. You must ask the plan, and the README has named it: ECMA-404, the standard for JSON. There, a number is described like this: an optional minus. Then either a single `0`, or a digit from 1 to 9 with any further digits. After that, optionally a point with digits, and optionally an exponent. So `.5` is not JSON. The library is right, and the server sends something that is not allowed.

It is half past ten. You write to your boss: "The new server sends `.5`. JSON demands `0.5` (ECMA-404, numbers). Our library is right. The server should be corrected." And you add your small program, so that everybody can check it.

::: bug-story The most copied book about code
In the middle of the 1970s, a professor in Sydney, John Lions, wanted to show his students how an operating system really works. He took the source code of Unix, Edition 6, had it printed, and wrote a second booklet for it: an explanation, function by function. The whole kernel was small enough for one person to read in one semester.

AT&T, the company to which Unix belonged, had allowed universities to use the source. But with the next edition, at the end of the 1970s, it forbade using the code in teaching. The book could not be sold any more.

So it was photocopied, and the copies were photocopied again. For nearly twenty years, students all over the world read pages that could hardly be deciphered. It is said to be the most copied book in the history of computers. Many who later built operating systems themselves have learned from it. In 1996, it was finally printed officially.

People did not make this effort because of a pretty text. They wanted to read *good, real code, with an explanation*. Today, millions of programs are open to you with one `git clone`. In 1980, people would have given a lot for that.
:::

## Prove that you have understood it [Core]

After reading, you have an idea. Is it right? There is a simple test: **predict something that you have not tried yet.** From the code of these functions, you should be able to say what happens with the following six. We put them into `[]`, so each one is an array with a single value. Decide for each: 1 (allowed) or 2 (not allowed)?

`5.`   `-0`   `00`   `1e5`   `1e`   `+3`

```console needs="FreeRTOS" continue
$ ./try '[5.]' '[-0]' '[00]' '[1e5]' '[1e]' '[+3]'
2  [5.]
1  [-0]
2  [00]
1  [1e5]
2  [1e]
2  [+3]
```

- `5.`: `skipDecimals` skips the point only if a digit follows. So the place stays in front of the point. And a point is not allowed there. So 2.
- `-0`: a minus, then the single `0`. Allowed.
- `00`: only the first `0` is skipped. The long comment in the function describes exactly this. Then a second `0` stands where a `,` or a `]` should be.
- `1e5`: `1`, no point, then an `e` with a digit. Allowed.
- `1e`: as with `5.`, an `e` without digits is not skipped.
- `+3`: `skipNumber` knows only the minus. So `skipDigits` sees a `+`, which is not a digit.

If one of your predictions was wrong, you have found a gap in your understanding, and it is cheap to close it now.

And the **tests** of a project are often its best documentation. They show how the functions are meant to be used, and which strange cases somebody has thought about. Here is a list of names, and one of the cases:

```console needs="FreeRTOS" continue
$ grep -c '^void test_' coreJSON/test/unit-test/core_json_utest.c
18
$ grep '^void test_JSON_V' coreJSON/test/unit-test/core_json_utest.c
void test_JSON_Validate_Invalid_Params( void )
void test_JSON_Validate_Legal_Documents( void )
void test_JSON_Validate_Illegal_Documents( void )
void test_JSON_Validate_Partial_Documents( void )
$ grep -A 4 '^void test_JSON_Max_Depth' coreJSON/test/unit-test/core_json_utest.c
void test_JSON_Max_Depth( void )
{
    JSONStatus_t jsonStatus;
    char * maxNestedObject, * maxNestedArray;
```

::: in-firmware Where does firmware begin?
In firmware, `main` is only one of several starting points: an interrupt calls its handler, and the scheduler starts each task. So the map has three starting points: the **linker script** (what is where in memory?), the **vector table** (which interrupts are used, and by which functions?), and the list of **tasks**, so all calls of `xTaskCreate`. With these three, you know all code that can start running by itself. After that, look for the file with the pins. Names such as `PIN_PUMP` tell you what is connected.
:::

## The first change [Core]

Suppose the customer cannot change the server. Your boss decides: "Accept `.5` as well." The change itself is small. But you are a guest in this code:

1. **First the test.** Write down what works today, and what should work tomorrow. All old results must stay.
2. **As small as possible.** Do not tidy up. Do not rename anything. Do not correct the layout "on the way".
3. **In the dialect of the house.** If they write `if( x == true )`, then so do you, even if you do not like it.
4. **Is this the right place?** Perhaps one should not change a foreign library at all. With the next update, your change will be gone. Often it is better to repair the text *before* it gets into the library, in your own code.
5. **Leave a trace.** The commit says why: "Server X sends `.5`, see ticket 1234." (A *ticket* is an entry in the list of problems and tasks of a team.)

Point 4 is the most important one here. A library that is used by many people should not be changed for one wrong server. A small function of your own that turns `.5` into `0.5` before the library sees it does the same, and it survives every update. (This is exercise 4.)

::: mistake "This is nonsense, I will tidy it up"
```c file=nonsense.c part flags="-Wconversion -Wshadow"
#include <stdint.h>

uint16_t read_counter(volatile const uint16_t *high, volatile const uint16_t *low);

/* The counter of the chip has 16 bits, in two registers: the upper 8 and the lower 8. */
uint16_t read_counter(volatile const uint16_t *high, volatile const uint16_t *low)
{
    uint16_t h = *high;
    uint16_t l = *low;

    if (*high != h) {           /* what is this good for? */
        h = *high;
        l = *low;
    }
    return (uint16_t)(h << 8 | l);
}
```

**What you see:** the function reads the same register up to three times. "Nonsense", thinks the new colleague, and deletes the `if`. All tests pass.

**Why it was there:** the counter goes on running between the two reads. If it jumps from `0x01FF` to `0x0200` at exactly this moment, one gets the old high part, and the new low part: `0x0100`. The `if` notices this: the high part has changed in the meantime, so both are read once more. The dangerous moment comes once in some thousands of reads, and the tests do not play it. After the change, the device shows a wrong value every few days, and nobody knows why.

**How to avoid it:** if something looks stupid, first assume that you are missing a piece of information. (This rule is known as *Chesterton's fence*: do not take a fence down before you know why it was put up.) Look in the history: `git blame file.c` shows the commit of each line, and `git log -S 'text'` lists the commits in which a text was added or removed. (The newest is at the top, so the last one in the list is the one that brought it in.) Ask somebody. If nobody knows, build a fake that produces the strange case, and look at what happens. Then write the answer into a comment for the next one.
:::

Some shorter ones:

- **Believing the comments.** They were true when they were written. If comment and code disagree, the code tells you what happens, and the comment perhaps what was meant.
- **Wanting to understand everything.** After two hours, stop and ask: do I need this for my question?
- **Not asking for too long.** Try it yourself for half an hour. Then ask a colleague, and bring what you have found out. This is a good question: "I thought that X calls Y, but the debugger shows Z. What am I missing?"
- **Keeping the knowledge for yourself.** What you had to find out with effort today, the next person will search for as well. Put your map into the README.

::: wondering
**And if the code is really bad?** Then this method is even more important. In bad code, names lie, and one function does five things. The debugger does not lie. Begin with tests that record today's behaviour ([Clean code](20-02-clean-code-and-documentation.md)), and improve only the places that you have to touch.

**Can I not let an AI explain it to me?** Yes, this is a good help for the first overview, and for single lines that you do not understand. But treat its answer like that of a colleague who has only glanced at it: often right, sometimes wrong, and always sure of itself. The step "prove it with an experiment" remains your work.

**How do I get better at it?** By doing it. Read a small, good project from time to time, with a question of your own. "How does it do X?" is enough.
:::

## Good programs for reading [Deeper]

Small enough for a weekend, and written well:

| Project | Lines, about | What one can learn |
|---|---|---|
| **coreJSON** | 1,900 | a parser without `malloc`, by MISRA rules |
| **FreeRTOS: `list.c`, `queue.c`** | 200, 3,000 | you know these from the outside already |
| **kilo**, a text editor by Salvatore Sanfilippo | 1,000 | terminal, files, everything in one file |
| **zlib**, module by module | 10,000 and more | compression, very careful C for every compiler |
| **Lua** | 30,000 | a whole programming language, famous for its clear structure |
| **SQLite** | 150,000 and more | how to test: there is far more test code than program |

(The numbers are rough, and change with each version. You find all of them on the internet by their names.) Try to find an answer in each of them. For example: how does kilo know how wide the window is? Where does Lua store the names of its variables?

## Letting the compiler draw the map [Expert]

A complete picture of who calls whom is called a **call graph**. GCC can help with it. With `-fcallgraph-info`, it writes a file with the ending `.ci` for each source file. In it, there is one line for each call, with `sourcename` (who calls) and `targetname` (who is called). Here are the targets of `skipNumber`. (`-fno-stack-protector` switches off a security check that would otherwise appear as one more call.)

```console needs="FreeRTOS" setup="ln -s $FREERTOS/../coreJSON coreJSON"
$ gcc -c -fno-stack-protector -fcallgraph-info -I coreJSON/source/include coreJSON/source/core_json.c -o json.o
$ grep 'sourcename: "[^"]*skipNumber"' json.ci | sed 's/.*targetname: "\([^"]*\)".*/\1/' | sort -u
__assert_fail
coreJSON/source/core_json.c:skipDecimals
coreJSON/source/core_json.c:skipDigits
coreJSON/source/core_json.c:skipExponent
```

(The file name in front belongs to `static` functions, because there can be several with the same name.) In words: `skipNumber` calls `skipDigits`, `skipDecimals` and `skipExponent`, and `__assert_fail`, which comes from the macro `assert`. The format can be turned into a picture with other tools. But for more than about 50 functions, such a picture is only a ball of wool. A map is good because it leaves things *out*.

Calls through function pointers are missing in every such list. There, only the debugger, or a search for the places where the pointer is stored, will help.

## Exercises [Core]

Save your answers in `my-work/20-07/`, and check them from there with
`python3 ../../tools/try.py 20-07 1`.

::: exercise 1 What does it do?
You find this function in an old program, without any comment. First predict the output. Then say in one sentence what the function does.

```c file=ex1-start.c
#include <stdio.h>

static int fn(const char *p)
{
    int a = 0, b = 0;
    while (*p) {
        if (*p == ' ')
            b = 0;
        else if (!b) {
            b = 1;
            a++;
        }
        p++;
    }
    return a;
}

int main(void)
{
    printf("%d %d %d\n", fn("to be or not"), fn("  hello  "), fn(""));
    return 0;
}
```

```output for=ex1-start.c predict
4 1 0
```

Then save it as `ex1.c`. Give the function, `a`, `b` and `p` names that say what they are, and use the right type for `b`. The function gets a comment of one line. The output stays the same.

::: hint
Play it through with `"to be"`. When exactly does `a` grow? In which state is `b` then?
:::

::: solution
```c file=ex1.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

/* How many words are in the text? Only spaces separate them. */
static int count_words(const char *text)
{
    int words = 0;
    bool in_word = false;

    for (; *text != '\0'; text++) {
        if (*text == ' ') {
            in_word = false;
        } else if (!in_word) {
            in_word = true;             /* a new one begins here */
            words++;
        }
    }
    return words;
}

int main(void)
{
    printf("%d %d %d\n", count_words("to be or not"), count_words("  hello  "),
           count_words(""));
    return 0;
}
```

```output for=ex1.c
4 1 0
```

`b` was the key: it only ever became 0 or 1. So it is a yes-or-no question, and the question is "are we inside of a word?".
:::
:::

::: exercise 2 Write down what it does today
Before you may change `old_round`, you need a test that records its behaviour. Nobody can tell you what is right. So find it out with the function itself. Replace the `-999` in the table by the values that it really returns, and save the program as `ex2.c`. It should print `6 cases, 0 different`. Do not change `old_round`.

```c file=ex2-starter.c starter
#include <stdio.h>

/* Rounds cents to the next 5 cents. Or something like that. */
static int old_round(int cents)
{
    int rest = cents % 5;

    if (rest >= 3) {
        return cents - rest + 5;
    }
    return cents - rest;
}

int main(void)
{
    static const struct {
        int cents;
        int today;
    } cases[] = {
        {0, -999}, {12, -999}, {13, -999}, {100, -999}, {-12, -999}, {-13, -999},
    };
    int different = 0;

    for (int i = 0; i < 6; i++) {
        int result = old_round(cases[i].cents);

        if (result != cases[i].today) {
            different++;
            printf("%d: %d, expected %d\n", cases[i].cents, result, cases[i].today);
        }
    }
    printf("6 cases, %d different\n", different);
    return different == 0 ? 0 : 1;
}
```

::: hint
Let it run. The program itself tells you the values. But look at each one: does it surprise you?
:::

::: solution
```c file=ex2.c flags="-Wconversion -Wshadow"
#include <stdio.h>

/* Rounds cents to the next 5 cents. Or something like that. */
static int old_round(int cents)
{
    int rest = cents % 5;

    if (rest >= 3) {
        return cents - rest + 5;
    }
    return cents - rest;
}

int main(void)
{
    static const struct {
        int cents;
        int today;
    } cases[] = {
        {0, 0}, {12, 10}, {13, 15}, {100, 100}, {-12, -10},
        {-13, -10},                     /* strange: 13 becomes 15. See the text */
    };
    int different = 0;

    for (int i = 0; i < 6; i++) {
        int result = old_round(cases[i].cents);

        if (result != cases[i].today) {
            different++;
            printf("%d: %d, expected %d\n", cases[i].cents, result, cases[i].today);
        }
    }
    printf("6 cases, %d different\n", different);
    return different == 0 ? 0 : 1;
}
```

```output for=ex2.c
6 cases, 0 different
```

You have found something: 13 becomes 15, but -13 becomes -10. In C, the rest of a negative number is negative, so `rest >= 3` is never true. Is this a mistake? Perhaps there are never negative amounts. Or perhaps the accounting has relied on it for ten years. Do not repair it quietly. Write the strange case into the test, and *ask*.
:::
:::

::: exercise 3 Somebody has tidied up
A colleague found the function `next_id` too complicated, and has "simplified" it. Since then, customers complain now and then. The old code is gone, but `git log` still shows the message of the commit in which it was once written:

```text
"Never hand out 0: the server treats it as 'no device' (ticket 88).
 And skip 13: the old card readers cannot store it."
```

Repair the function so that it keeps both rules again, and give it a comment, so that nobody simplifies it a second time. Save it as `ex3.c`. It should print:

```
11 12 14 15
253 254 255 1 2
```

```c file=ex3-starter.c starter
#include <stdint.h>
#include <stdio.h>

static uint8_t id;

static uint8_t next_id(void)
{
    id++;               /* simplified */
    return id;
}

static void show(uint8_t from, int count)
{
    id = from;
    for (int i = 0; i < count; i++) {
        printf("%d%c", next_id(), i + 1 < count ? ' ' : '\n');
    }
}

int main(void)
{
    show(10, 4);
    show(252, 5);
    return 0;
}
```

::: hint
What comes after 255 in a `uint8_t`? And is it enough to add 1 once more at 13?
:::

::: solution
```c file=ex3.c
#include <stdint.h>
#include <stdio.h>

static uint8_t id;

/* 1 to 255, and then again 1. Two numbers are left out on purpose:
   0:  the server treats it as "no device" (ticket 88)
   13: the old card readers cannot store it */
static uint8_t next_id(void)
{
    do {
        id++;
    } while (id == 0 || id == 13);
    return id;
}

static void show(uint8_t from, int count)
{
    id = from;
    for (int i = 0; i < count; i++) {
        printf("%d%c", next_id(), i + 1 < count ? ' ' : '\n');
    }
}

int main(void)
{
    show(10, 4);
    show(252, 5);
    return 0;
}
```

```output for=ex3.c
11 12 14 15
253 254 255 1 2
```

The knowledge was there all the time, but only in the commit message. There, the colleague did not look. In the comment beside the line, nobody can miss it.
:::
:::

::: exercise 4 From an empty file
Now you solve the problem from the beginning of the chapter. The library stays as it is, and you do not need it here. Write a program `ex4.c` with a function that repairs the text before the library sees it: `static bool repair_numbers(const char *in, char *out, size_t size)`. It copies the text, and puts a `0` in front of each point that has no digit directly in front of it. Inside of texts in quotation marks, nothing is changed. If `out` is too small, it returns false.

`main` repairs each of its arguments, with room for 40 characters including the `'\0'`, and prints the result, or `too long`:

```
$ ./ex4 '{"temp": .5}' '[-.5,1.5,.25]' '{"a.b": ".5"}' '"................................................"'
{"temp": 0.5}
[-0.5,1.5,0.25]
{"a.b": ".5"}
too long
```

Assume that there is no `\"` inside of the texts.

::: hint
While copying, remember two things: am I inside of quotation marks? And what was the last character?
:::

::: solution
```c file=ex4.c args="'{\"temp\": .5}' '[-.5,1.5,.25]' '{\"a.b\": \".5\"}' '\"................................................\"'" flags="-Wconversion -Wshadow"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

/* Some servers send .5, but JSON demands 0.5. Puts the 0 in front, except in texts.
   Returns false if out is too small. There must be no \" in the texts. */
static bool repair_numbers(const char *in, char *out, size_t size)
{
    bool in_text = false;
    char before = ' ';
    size_t used = 0;

    for (; *in != '\0'; in++) {
        bool is_missing = *in == '.' && !in_text && !isdigit((unsigned char)before);

        if (used + (is_missing ? 2 : 1) >= size) {
            return false;
        }
        if (is_missing) {
            out[used] = '0';
            used++;
        }
        out[used] = *in;
        used++;
        if (*in == '"') {
            in_text = !in_text;
        }
        before = *in;
    }
    out[used] = '\0';
    return true;
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        char repaired[40];

        printf("%s\n", repair_numbers(argv[i], repaired, sizeof repaired) ? repaired
                                                                         : "too long");
    }
    return 0;
}
```

```output for=ex4.c
{"temp": 0.5}
[-0.5,1.5,0.25]
{"a.b": ".5"}
too long
```

If the library is updated tomorrow, this function goes on working. And on the day on which the server is corrected, you can take it out again, without leaving a trace.
:::
:::

::: challenge 5 Draw a map
Write `ex5.c`, a tool that shows who calls whom in a C file. It reads the source from the standard input. To keep it possible, the source follows simple rules, as in this book:

- A function begins in the first column, and its line contains a `(` but no `;`. Its name is the word directly in front of the first `(`.
- It ends with a `}` in the first column.
- Lines that begin with `#` or `/*` or a space in the first column never begin a function.
- A *call* is a word inside of a function, directly followed by `(`, and it is the name of a function that is defined in the same file, *earlier or later*. Calls that stand in comments or in texts may be counted, too.

For each function, in the order of the file, print its name and the functions that it calls, each one once, in the order in which they are defined. If it calls none of them, print `-`. There are at most 50 functions with names of at most 40 characters, and at most 1000 lines with at most 200 characters.

For the input

```text
static int twice(int x)
{
    return x + x;
}
int main(void)
{
    printf("%d", twice(twice(2)));
    show(3);
    if (twice(1)) return 0;
}
void show(int n)
{
    printf("%d", n);
}
```

it prints:

```
twice: -
main: twice, show
show: -
```

::: hint
Two passes: first read all lines into memory and collect the names. Then go through the functions again and look for calls.
:::

::: hint
For a table of calls, `bool calls[50][50]` is enough: `calls[a][b]` means that a calls b. Then the order and "each one once" come by themselves.
:::

::: hint
For each `(` in a line, walk back over letters, digits and `_`. What you have then is a word. Look for it in the list of names.
:::

::: solution
```c file=ex5.c input="static int twice(int x)\n{\n    return x + x;\n}\nint main(void)\n{\n    printf(\"%d\", twice(twice(2)));\n    show(3);\n    if (twice(1)) return 0;\n}\nvoid show(int n)\n{\n    printf(\"%d\", n);\n}\n" flags="-Wconversion -Wshadow"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_FUNCTIONS  50
#define MAX_LINES    1000

struct name {
    char text[41];
};

static char lines[MAX_LINES][202];
static struct name names[MAX_FUNCTIONS];
static bool calls[MAX_FUNCTIONS][MAX_FUNCTIONS];

/* The word that ends directly in front of paren. It may be empty. */
static struct name word_before(const char *line, const char *paren)
{
    struct name word = {""};
    const char *start = paren;

    while (start > line && (isalnum((unsigned char)start[-1]) || start[-1] == '_')) {
        start--;
    }
    snprintf(word.text, sizeof word.text, "%.*s", (int)(paren - start), start);
    return word;
}

static bool begins_function(const char *line)
{
    return (isalpha((unsigned char)line[0]) || line[0] == '_')
        && strchr(line, '(') != NULL && strchr(line, ';') == NULL;
}

/* -1 if it is not a function of this file */
static int find(const struct name *word, int count)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(names[i].text, word->text) == 0) {
            return i;
        }
    }
    return -1;
}

int main(void)
{
    int line_count = 0;
    int count = 0;
    int current = -1;           /* the function in which we are */
    int next = 0;

    while (line_count < MAX_LINES
           && fgets(lines[line_count], sizeof lines[0], stdin) != NULL) {
        const char *line = lines[line_count];

        if (begins_function(line) && count < MAX_FUNCTIONS) {
            names[count] = word_before(line, strchr(line, '('));
            count++;
        }
        line_count++;
    }

    for (int i = 0; i < line_count; i++) {
        if (begins_function(lines[i]) && next < count) {
            current = next;
            next++;
            continue;
        }
        if (lines[i][0] == '}') {
            current = -1;
        }
        if (current < 0) {
            continue;
        }
        for (const char *p = strchr(lines[i], '('); p != NULL; p = strchr(p + 1, '(')) {
            struct name word = word_before(lines[i], p);
            int called = find(&word, count);

            if (called >= 0) {
                calls[current][called] = true;
            }
        }
    }

    for (int a = 0; a < count; a++) {
        const char *between = " ";

        printf("%s:", names[a].text);
        for (int b = 0; b < count; b++) {
            if (calls[a][b]) {
                printf("%s%s", between, names[b].text);
                between = ", ";
            }
        }
        printf("%s\n", between[0] == ' ' ? " -" : "");
    }
    return 0;
}
```

```output for=ex5.c stream=stdout
twice: -
main: twice, show
show: -
```

Try it with your own programs: `./ex5 < ex5.c`. (`main` uses all the others.) With coreJSON, it is less successful, because there, the parameters are spread over several lines. For real code, take a tool with a real parser.
:::
:::

## Quiz [Core]

```quiz
Q: What comes first when you have to work with strange code?
- [ ] Reading the largest file from the top :: You would read a lot, and most of it for nothing.
- [ ] Improving the names, so that you can read it better :: You do not yet know what the names should say.
- [x] A question, and a small example that you can run :: Yes. Both together decide what you have to read.
why: Without a question, everything looks equally important.

Q: Where do you find the plan in many C files?
- [ ] At the top, as in a newspaper :: There are mostly the small helper functions.
- [x] At the bottom, because functions are defined before they are used :: Yes. Start from below, or from the header.
- [ ] In the comments at the end of each line :: They explain details.
why: Read the header first, then the public functions, then downwards into the details.

Q: What does `bt` in the debugger tell you about a strange program?
- [x] The path from `main` to the present place :: Yes: real calls, with their real values.
- [ ] All functions of the program :: Only those that are running right now.
- [ ] Whether the program is right :: This can only be answered by the plan.
why: One path is mostly enough for one question.

Q: You find an `if` that looks completely useless. What do you do?
- [ ] Delete it. If the tests pass, all is well :: In `read_counter`, all tests passed as well.
- [ ] Leave it, and tell nobody :: Then the next person has the same question.
- [x] Find out why it is there, with `git blame` and `git log`, and write the answer into a comment :: Yes.
why: Do not take the fence down before you know why it was put up.

Q: How do you find out whether you have really understood a function?
- [ ] By reading it three times :: One can misread the same thing three times.
- [x] By predicting the result for new inputs, and then trying them :: Yes. A wrong prediction shows exactly where the gap is.
- [ ] By asking whether it looks right :: It nearly always looks right.
why: As in every natural science: a guess, a prediction, an experiment.
```

## Summary [Core]

::: summary
- Never read from line 1. Begin with a question, and write it down.
- From far to near: README and folders, let it run, map, one path, one function, experiment.
- The header shows what can be called. The bottom of a C file often shows the plan.
- Let the debugger show you the path: breakpoint, `run`, `bt`.
- In a function: signature, end, normal case, special case. With a pencil.
- Code says what happens. Whether it is right, only the plan says.
- As a guest: first a test, a small change, the dialect of the house, and a trace of why.

| You want to know | Command |
|---|---|
| how large it is | `wc -l src/*.c` |
| what can be called | read the `.h` files |
| who uses it | `grep -rn 'name(' src` |
| how we got here | `break name`, `run`, `bt` |
| who wrote this, and why | `git blame file.c` |
| when a text came in | `git log -S 'text'` |
:::

You can now find your way in code that you have never seen. With this, all free programs in the world are open to you, as examples and as teachers. The next chapter is about how to go on from here.
