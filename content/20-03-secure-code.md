# Secure code

A small device has a login. The name can have up to 7 letters. Every visitor is a normal user, such as `anna`. Only a technician may change the settings, and for that, one needs a special key, which this short program leaves out:

```c file=login.c broken input="anna\naaaaaaaaX\n"
/* BROKEN - do not copy */
#include <stdio.h>

struct session {
    char name[8];
    char is_technician;         /* 0: no, everything else: yes */
};

static void read_name(struct session *s)
{
    char *p = s->name;
    int c = getchar();

    while (c != '\n' && c != EOF) {
        *p++ = (char)c;
        c = getchar();
    }
    *p = '\0';
}

int main(void)
{
    for (int i = 0; i < 2; i++) {
        struct session s = {.is_technician = 0};

        printf("name: ");
        read_name(&s);
        printf("%s\n", s.is_technician ? "welcome, technician" : "welcome, user");
    }
    return 0;
}
```

```output for=login.c predict
name: anna
welcome, user
name: aaaaaaaaX
welcome, technician
```

The second visitor typed eight times `a` and an `X`. They have no key for the technician. But `read_name` never checks how long the name is. The array has room for 8 characters, and the ninth one, the `X`, was written directly behind it. That is where `is_technician` is. And everything that is not 0 means yes.

You know this mistake: it is a write behind the end of an array, and so undefined behaviour. (On your computer, something else may happen.) Until now, you have thought of it as an *accident*. Somebody has a long name, and the program crashes. In this chapter, we look at the same mistake with other eyes. Here, somebody has tried out what happens *on purpose*.

::: goals
- Find the border between your program and the outside world
- Ask five questions about everything that crosses it
- Read the numbers CWE and CVE, and know the most frequent weaknesses of C programs
- Know what CERT C is, and let a tool check some of its rules
- Build a device so that one mistake is not yet a catastrophe
:::

## A clever opponent [Core]

Normal errors are random. A user makes a typing mistake, a cable is loose. You can count on rare cases being rare.

An **attacker** is somebody who wants your program to do something that you did not intend: to get data, money or control over the device. For them, the calculation is different. They look for the one case that you forgot, and then produce exactly this case, as often as they want. "This hardly ever happens" is no argument any more. For the attacker, it happens every time.

So **secure code** needs a different question. Not "does it work with good input?", but "what is the *worst* that anybody can send me?"

A mistake that an attacker can use is called a **vulnerability**. Very many of them are not brilliant tricks. They are ordinary C mistakes that you already know, in a place that can be reached from outside.

### Where is the border?

You cannot suspect every line. If each function checks everything again, nobody can read the program any more. Instead, draw a line: on one side the outside world, on the other your own code. This line is called the **trust boundary**.

```flow alt="Data from outside, such as network, files, keyboard, and cable, comes to one checking function. If it is all right, it goes on into the inner program as checked types. If not, it is refused."
Bytes from outside -> Length, size, characters allowed?
Length, size, characters allowed? -no-> refuse it [bad]
Length, size, characters allowed? -yes-> Checked values in a structure -> The rest of the program [good]
```

What comes from outside? More than one thinks:

- everything from a network, a cable, a radio or a serial port
- files, also "your own" settings file: somebody may have changed it
- the arguments of the program, and the environment variables (`getenv`)
- in a device: the sensor, if somebody can replace it, and the update on the USB stick

At this line, bytes are turned into *checked values*. Behind it, the program may rely on them. There, `assert` is the right tool, because a wrong value would now be a mistake of your own.

::: mental-model The security check at an airport
Everybody goes through *one* place, where bags are opened and searched. Nobody gets past it, not even the pilot. Behind it, people can move freely between the shops and the gates. Nobody searches them again at every door.

This works for two reasons: there is only one entrance, and the check comes *before* everything else. A side door that nobody watches would make the whole effort worthless.

**Where this breaks down:** at the airport, somebody who has been checked stays harmless. In a program, a checked value can become dangerous again if you calculate with it: 200 pieces are allowed, 400 bytes per piece are allowed, but the product may be too large for its type. So results that become a size or an index need another look.
:::

## Five questions at the border [Core]

For each piece of data from outside, ask these five questions:

| Question | Without the check |
|---|---|
| 1. **How long** is it? | writing or reading behind the end |
| 2. **How large** can the number be? Can it be negative? | wrong index, overflow when calculating |
| 3. **Which characters** are allowed? | a file name with `/`, a command with `;` |
| 4. **How often** and how much? | memory full, disk full, device busy |
| 5. **Who** is it, and are they allowed to do this? | everybody is a technician |

Here is an example in which the second question was forgotten. A device receives a list of measured values. First comes the number of values, in two bytes, then the values with 8 bytes each:

```c file=list.c broken
/* BROKEN - do not copy */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* count comes from the network */
static int64_t *make_list(uint16_t count)
{
    uint16_t bytes = (uint16_t)(count * 8);     /* 8 bytes each */
    int64_t *list = malloc(bytes);

    if (list == NULL) {
        return NULL;
    }
    printf("%d values, %d bytes\n", count, bytes);
    for (int i = 0; i < count; i++) {
        list[i] = 0;
    }
    return list;
}

int main(void)
{
    free(make_list(100));
    free(make_list(8193));
    return 0;
}
```

```output for=list.c tool=sanitizer match="heap-buffer-overflow" lines=4-6
[...]
==803==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x6cae7dfe0018 at pc 0x60cd62ff83b7 bp 0x7ffeb4632220 sp 0x7ffeb4632210
WRITE of size 8 at 0x6cae7dfe0018 thread T0
    #0 0x60cd62ff83b6 in make_list /tmp/cbook-0yez15os/sanitizer-139/20-03-secure-code/list.c:17
[...]
```

```output for=list.c stream=stdout lines=1-2 match="8193 values, 8 bytes"
100 values, 800 bytes
8193 values, 8 bytes
```

For 100 values, everything is right: 800 bytes. For 8193 values, one needs 65,544 bytes. But the largest number in a `uint16_t` is 65,535. What is left is 65,544 - 65,536 = 8. So the program gets memory for *one* value, and then writes 8193 of them into it. (The first box is the report of the AddressSanitizer. The second box shows what the program itself had printed until then.)

The programmer was not careless. They looked at the result of `malloc`, and they calculated the size. But nobody asked how large `count` may be, and so the *calculation* went over the end of its type. An attacker finds such numbers by trying, and a program for [fuzzing](12-06-coverage-and-fuzzing.md) does as well.

The cure is a limit from the *task*, and not from the type. How many values does this device send at most? If it is 1000, then say so:

```c file=list-good.c flags="-Wconversion -Wshadow"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VALUES 1000

/* count comes from the network. NULL if it is too large, or without memory. */
static int64_t *make_list(uint16_t count)
{
    if (count == 0 || count > MAX_VALUES) {
        return NULL;
    }
    return calloc(count, sizeof(int64_t));
}

int main(void)
{
    const uint16_t counts[] = {100, 8193, 0};

    for (int i = 0; i < 3; i++) {
        int64_t *list = make_list(counts[i]);

        printf("%d: %s\n", counts[i], list != NULL ? "ok" : "refused");
        free(list);
    }
    return 0;
}
```

```output for=list-good.c
100: ok
8193: refused
0: refused
```

The `if` in `make_list` answers question 2, and with it also "how much memory?" from question 4. And `calloc` gets both numbers and does the multiplication itself. If the product does not fit into a `size_t`, it returns `NULL`. (For your own calculations, there are functions such as `ckd_mul`. See [C23 library](13-21-c23-library.md).)

### Allow, do not forbid

For the third question, there are two ways. One can list what is *forbidden*, or list what is *allowed*. The second one is nearly always right:

::: mistake The list of forbidden things
A web page of a device shows log files. The user chooses the name. In a path, `../` means "one folder up". So with `../passwords.txt`, one gets out of the folder `logs`. "`../` is dangerous", thinks the programmer, "so I take it out":

```c file=forbid.c broken
/* BROKEN - do not copy */
#include <stdio.h>
#include <string.h>

/* Removes every "../" from the name. */
static void clean(char *name)
{
    char *found = strstr(name, "../");

    while (found != NULL) {
        memmove(found, found + 3, strlen(found + 3) + 1);
        found = strstr(found, "../");
    }
}

int main(void)
{
    char a[] = "../passwords.txt";
    char b[] = "....//passwords.txt";

    clean(a);
    clean(b);
    printf("logs/%s\n", a);
    printf("logs/%s\n", b);
    return 0;
}
```

```output for=forbid.c
logs/passwords.txt
logs/../passwords.txt
```

**What you see:** the first attempt is stopped. The second one gets out of the folder `logs` all the same.

**Why:** in `....//`, there is a `../` in the middle. If one removes it, the characters to its left and right move together, and form a new `../`: two dots from the left, and the last `/` from the right. The program goes on searching at the place where it has just removed something. But the new `../` begins two characters *before* this place, so it is not found.

**Fixed:** do not repair anything. Say what a good name looks like, and refuse everything else:

```c file=allow.c flags="-Wconversion -Wshadow"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* 1 to 20 characters: letters, digits, '-' and '_'. */
static bool is_log_name(const char *name)
{
    size_t length = strlen(name);

    if (length < 1 || length > 20) {
        return false;
    }
    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)name[i];

        if (!isalnum(c) && c != '-' && c != '_') {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *names[] = {"may-2026", "../passwords", "....//passwords", ""};

    for (int i = 0; i < 4; i++) {
        printf("\"%s\": %s\n", names[i], is_log_name(names[i]) ? "ok" : "refused");
    }
    return 0;
}
```

```output for=allow.c
"may-2026": ok
"../passwords": refused
"....//passwords": refused
"": refused
```

The program can then build the path by itself, with fixed parts: `logs/`, the checked name, `.txt`.

**How to avoid it:** a list of forbidden things is never complete, because you would have to know every trick. A list of allowed things is short, and you know it.
:::

```quiz
Q: A program receives an age as text. Which check is the best one?
- [ ] No letters, no `;`, no `%` and no spaces :: And what about `-5`, or 99999999999?
- [x] One to three digits, and the number is from 0 to 150 :: Yes: it says what is good. Everything else is refused.
- [ ] None. If it is wrong, the user will notice it :: This user *wants* it to be wrong.
why: Allow, do not forbid. And the limits come from the task.
```

## Weaknesses have numbers [Core]

If two people talk about "a buffer problem", they may mean different things. So the American organisation MITRE keeps two lists. They sound alike, but they are quite different:

- **CWE** (Common Weakness Enumeration) is a list of the *kinds* of mistakes. CWE-787 is "writing outside of the bounds", in any program.
- **CVE** (Common Vulnerabilities and Exposures) is a list of *single cases*. CVE-2014-0160 is one certain mistake in one certain version of OpenSSL. You know it as [Heartbleed](05-02-arrays.md).

So a CVE is one patient, and a CWE is the illness. Heartbleed has the illness CWE-125, reading outside of the bounds.

Each year, MITRE publishes a list of the 25 most dangerous weaknesses, for programs in all languages. For each one, it combines how often it was behind a published case, and how serious these cases were. In the list for 2025, places 5 to 9 are all old friends of C programmers:

| Place in 2025 | Number | Weakness | In this book |
|---|---|---|---|
| 5 | CWE-787 | writing outside of the bounds | [Arrays](05-02-arrays.md) |
| 6 | CWE-22 | a path leads out of its folder | this chapter |
| 7 | CWE-416 | use after `free` | [Ownership](07-04-ownership-and-memory-bugs.md) |
| 8 | CWE-125 | reading outside of the bounds | [Arrays](05-02-arrays.md) |
| 9 | CWE-78 | a command for the shell is put together from input | [Ending a program](10-08-ending-a-program.md) |

(The first four places belong mostly to websites and databases.) And some more that you will meet in C:

| Number | Weakness | In this book |
|---|---|---|
| CWE-190 | overflow when calculating | [Integer conversions](04-08-integer-conversions.md), and `list.c` above |
| CWE-134 | input is used as the format of `printf` | [Printing with printf](02-03-printing-with-printf.md) |
| CWE-476 | `NULL` is followed | [Addresses and pointers](06-01-addresses-and-pointers.md) |
| CWE-367 | between check and use, something changes | [Files and folders](15-03-files-and-folders-on-linux.md) |
| CWE-252 | a result is not checked | [Error handling](20-01-error-handling.md) |
| CWE-798 | a password is fixed in the program | the story of Mirai below |

What are the numbers good for? You can look them up at `cwe.mitre.org`, with examples and cures. Tools write them into their reports. And you can search for all your mistakes of *one* kind: whoever has found one CWE-190 will look for multiplications in the whole program.

## CERT C: rules for security [Core]

You know MISRA C from [the last part](19-13-misra-c.md). The **SEI CERT C Coding Standard** has another aim. MISRA began with cars and wants to keep the language small. CERT C comes from a security team at Carnegie Mellon University in the USA. It allows all of C, but lists the places where one gets hurt. And it can be read for free on the internet, with wrong and right examples for each rule.

Each rule has a name with three parts, for example `STR31-C`: the topic (here strings), a number, and the language. Some that you can explain already:

| Rule | In our own words |
|---|---|
| `ARR30-C` | do not use a pointer or an index outside of the array |
| `STR31-C` | make sure there is enough room for the text and its `'\0'` |
| `INT30-C`, `INT32-C` | no overflow, first for unsigned numbers, then for signed ones |
| `FIO30-C` | no input as a format string |
| `MEM30-C` | do not use freed memory |
| `ERR33-C` | look at the errors that the library reports |
| `ENV33-C` | do not call `system` |
| `MSC30-C` | do not use `rand` where chance matters |

There are *rules*, which must be kept, and *recommendations*, which are good advice. For each rule, the authors gave 1 to 3 points for three questions. How **serious** is it if one breaks the rule (3: very)? How **likely** is it that this leads to a vulnerability (3: very)? How **cheap** is the correction (3: very)? The three numbers are multiplied. Mistakes with 3 × 3 × 3 = 27 are corrected first: dangerous, likely, and quickly repaired. This is a clever way to put any list of problems into an order.

clang-tidy knows some of the rules. Here is a program that shows the first lines of a file. It uses the command `head -n 2 notes.txt`, which prints the first two lines:

```c file=show.c broken args="2 notes.txt" sanitize-off="only its messages are of interest here"
/* BROKEN - do not copy */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char command[100];

    if (argc != 3) {
        return 1;
    }
    int lines = atoi(argv[1]);

    snprintf(command, sizeof command, "head -n %d %s", lines, argv[2]);
    return system(command);
}
```

```text file=notes.txt
first line
second line
third line
```

```output for=show.c
first line
second line
```

```console needs="clang-tidy" match="cert-err34-c[\s\S]*cert-env33-c"
$ clang-tidy --quiet -checks='-*,cert-*' show.c -- -std=c17 2>/dev/null | grep warning
~/20-03-secure-code/show.c:12:17: warning: 'atoi' used to convert a string to an integer value, but function will not report conversion errors; consider using 'strtol' instead [cert-err34-c]
~/20-03-secure-code/show.c:14:5: warning: the value returned by this function should not be disregarded; neglecting it may lead to errors [cert-err33-c]
~/20-03-secure-code/show.c:14:5: note: cast the expression to void to silence this warning
~/20-03-secure-code/show.c:15:12: warning: calling 'system' uses a command processor [cert-env33-c]
$ gcc -std=c17 -Wall -Wextra show.c -o show
$ ./show 1 "notes.txt; echo and now anything else"
first line
and now anything else
```

(`-checks='-*,cert-*'` means: switch all checks off, and then those for CERT C on. Behind `--` are the options for the compiler, and `2>/dev/null` throws away messages about the tool itself.)

GCC says nothing at all. clang-tidy finds three places. `atoi` cannot report an error. The result of `snprintf` is ignored, so nobody would notice that the command was cut off. And `system` starts a shell. The last call shows why this third one matters: the "file name" contains a whole second command, and the program runs it. A real attacker would not write `echo`.

The tool did not see the *cause*, which is that `argv[2]` comes from outside. It only knows that `system` is often dangerous. So the thinking remains your work. The right solution here is not to use a shell at all: open the file with `fopen` and print the lines yourself.

::: tip Which of the two?
For a device that can hurt people: MISRA. Such devices need a permission before they can be sold, and the inspectors ask for coding rules. For a program with a connection to the internet: CERT C. Many teams take a small set from both. The most important rules are the same.
:::

## When one wall falls [Core]

Even with great care, you will overlook something. So a good system has several walls, one behind the other. If one falls, the next one still stands. This is called **defence in depth**:

| Wall | How |
|---|---|
| 1. **Few entrances** | switch off what nobody needs: a web page nobody uses, test commands, the debug port |
| 2. **Check at the border** | the five questions |
| 3. **Find mistakes early** | sanitizers, fuzzing, static analysis |
| 4. **Make attacks hard** | `-fstack-protector-strong`, `-D_FORTIFY_SOURCE=3` and others from [GCC security](11-04-gcc-security-and-target-flags.md), and the MPU on a chip |
| 5. **Few rights** | the part that reads from the network must not be allowed to change the program |
| 6. **Be able to repair** | [signed updates](19-11-trusted-firmware.md), and a plan for who sends them |

The fifth one is the principle of **least privilege**: each part gets only the rights that it needs for its task. On a PC, these are separate processes with different users. On a chip, the MPU and the unprivileged mode do it. Suppose that somebody finds a mistake in the web page of the device, and makes it run their own code. Then this code still cannot open the valve, because the web page never had the right to do so.

::: bug-story Sixty-two passwords
In 2016, somebody wrote a program called *Mirai*. It looked for devices on the internet: cameras, video recorders, routers. It did not use a clever mistake in their code. It simply tried to log in, with 62 pairs of names and passwords that were built into it. They were the ones with which such devices left the factory, such as `admin` and `admin`, or `root` and `12345`.

Where it worked, Mirai ran on the device from then on, and waited for orders from its owner. This was enough for hundreds of thousands of devices. Nobody had changed the passwords. For some devices, it was not even possible, because the password was fixed in the firmware. And the owners noticed nothing, because the camera still showed its picture.

Whoever controlled such a crowd of devices could order all of them to send data to the same address at the same time. No computer can answer so many at once. On 21 October 2016, the target was a company named Dyn. It answers the question "at which address is this website?" for many others. Dyn was flooded, and could no longer answer the real questions. For hours, many people in the USA could not reach well-known websites, although these were running perfectly.

What does it teach? A password that is the same in every device is not a password. Each device needs its own, or must demand a new one at the first start. In the EU, the Cyber Resilience Act demands safe settings from the factory, and this is no longer only good advice.
:::

### Handling secrets

- **No secrets in the source.** A password in the program can be read by everybody who has the file: `strings program` shows all texts in it. If you delete it later, it is still in the history of Git.
- **Store no passwords**, only a *hash* that was made for this purpose and is slow on purpose, such as Argon2. You know what a hash is from [Trusted firmware](19-11-trusted-firmware.md). A random number is stored for each user, and goes into the calculation together with the password. So two users with the same password have different hashes, and nobody can prepare a list of hashes for frequent passwords.
- **Compare in constant time.** A comparison that stops at the first wrong byte takes a little longer for each right one. So an attacker tries all first letters, and takes the one that takes longest. Then the second letter, and so on. (See exercise 5.)
- **Delete afterwards**, with `explicit_bzero` or `memset_explicit`. The optimiser may [remove](09-02-what-the-optimiser-may-do.md) a normal `memset`.
- **No secrets in the log**, and no reasons for strangers: "wrong name or password", and not "this name does not exist". Write the exact reason only into your own log.

- **Chance for secrets** does not come from `rand`. It calculates its numbers from a start value. Whoever knows or guesses this value can calculate all of them in advance. Ask the system: `getrandom` on Linux, or the random number generator of the chip.

And the most important rule: **never invent your own encryption** (turning data into something that nobody can read without the key). Use a library that experts have examined for years, such as libsodium, Mbed TLS or OpenSSL. You cannot break your own encryption? That does not mean that nobody can.

::: in-firmware Somebody has the device on their table
A server stands behind a locked door. Your device lies on the attacker's table. They can open it, connect a debug probe, read the flash chip, and watch every wire. So before delivery, close the debug port with the option for it in the chip, switch off the test commands on the serial port, and never put one and the same secret key into all devices. If one is opened, only this one should be lost.
:::

## Mistakes everyone makes [Core]

::: mistake Trusting the length that somebody sends
```c file=echo.c broken
/* BROKEN - do not copy */
#include <stdio.h>
#include <string.h>

struct device {
    char message[16];
    char password[16];
};

/* The message says itself how long it is: "4:ping" */
static void answer(struct device *d, const char *request)
{
    int length = 0;
    const char *text = strchr(request, ':');

    if (text == NULL || sscanf(request, "%2d", &length) != 1) {
        return;
    }
    snprintf(d->message, sizeof d->message, "%s", text + 1);
    for (int i = 0; i < length; i++) {
        const char *bytes = (const char *)d;

        putchar(bytes[i] == '\0' ? '.' : bytes[i]);
    }
    putchar('\n');
}

int main(void)
{
    struct device d = {.password = "tulip"};

    answer(&d, "4:ping");
    answer(&d, "32:ping");
    return 0;
}
```

```output for=echo.c
ping
ping............tulip...........
```

**What you see:** for the second request, the device sends its password along.

**Why:** the request *claims* to be 32 characters long, but is only 4. The program checks that there is a number. It never compares it with what has really arrived. This is Heartbleed in small. No sanitizer reports it here, because all 32 bytes belong to the same structure.

**Fixed:** two comparisons, directly after reading the length. The first one is with what has arrived, and the second one with the room in `message`:

```c
    if (length < 0 || (size_t)length != strlen(text + 1)) {
        return;
    }
    if ((size_t)length >= sizeof d->message) {
        return;
    }
```

**How to avoid it:** a length from outside is a claim. Compare it with what you *have received*, and with what you *have room for*.
:::

Some shorter ones:

- **The check is on the wrong side.** The app on the telephone only allows 0 to 30 degrees. But an attacker does not use your app. They send bytes directly. The *device* must check.
- **"Nobody will find it."** A secret test command, a web page with an unusual address. Such things are found within days, by programs that try everything.
- **Check here, use there.** Between `access` and `open`, the file can be exchanged (CWE-367). Open it first, then ask the open file.
- **Old libraries.** Most programs contain more code of others than of their own. Keep a list of them with their versions, and look regularly for new CVEs.
- **An error opens the door.** `if (check_password() != WRONG)` also lets people in if the check could not be carried out. Turn it round: only an explicit yes counts.

::: wondering
**Is C to blame for all this?** Partly. Languages such as Rust, Java or Python do not allow a write behind the end of an array. That is why new programs with a connection to the internet are often no longer written in C. But fixed passwords, missing checks and commands for the shell exist in every language.

**Do I need this if my program is only for me?** Not all of it. But the five questions also find the ordinary mistakes. A program that survives an attacker also survives a cat on the keyboard.

**May I try such things on other people's devices?** No. In most countries, this is a crime, even if you mean well. Practise on your own programs. If you find a mistake in the product of somebody else by accident, report it to the maker in confidence, and give them time to repair it before you speak about it.
:::

## Measuring a border: the attack surface [Deeper]

All the places at which somebody can send you something form the **attack surface**. You can write it down as a table, for example for the thermostat:

| Entrance | Who can reach it? | What is the worst? | Wall |
|---|---|---|---|
| serial port | who stands in the cellar | set the target to 90 | limits in `set`, no test commands |
| settings in the EEPROM | who opens the device | nonsense values after the start | CRC, limits when loading |
| update | who has the file | a foreign program | signature |
| thermometer on a cable | whoever reaches the cable | put it into ice water: "it is cold" for ever | limit for the time of heating |

Such a table takes an hour, and is called a **threat model**. It nearly always brings a surprise. In this one, it is the last row: a glass of ice water is enough to let the heating run without end. The limit that helps against an attacker also helps if the thermometer has simply fallen off the wall and lies on the cold floor.

## What the rules cannot decide [Expert]

Unsigned overflow is a good example of how rules need judgement. In C, it is *defined*: the number starts again at 0. So UBSan reports nothing, and in a CRC or a ring buffer, it is wanted. In a size for `malloc`, it is a catastrophe. `INT30-C` therefore does not forbid it everywhere, but only where the result is used as a size, an index or a limit. A tool can hardly tell the two apart. So for each such rule, it must either report too much, or miss something. Clang has a switch for the first way: `-fsanitize=unsigned-integer-overflow` reports *every* unsigned overflow, also the wanted ones. GCC does not have it.

## Exercises [Core]

Save your answers in `my-work/20-03/`, and check them from there with
`python3 ../../tools/try.py 20-03 1`.

::: exercise 1 Predict, then close the hole
This function checks whether somebody may take a certain number of tickets. There are 100. What does the program print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>

static int left = 100;

static bool take(int wanted)
{
    if (wanted > left) {
        return false;
    }
    left -= wanted;
    return true;
}

int main(void)
{
    const int wishes[] = {30, 80, -500};

    for (int i = 0; i < 3; i++) {
        bool ok = take(wishes[i]);

        printf("%d: %s, %d left\n", wishes[i], ok ? "ok" : "refused", left);
    }
    return 0;
}
```

```output for=ex1-start.c predict
30: ok, 70 left
80: refused, 70 left
-500: ok, 570 left
```

Save it as `ex1.c`. Nobody may take fewer than 1 or more than 10 tickets at once. The output should then be:

```
30: refused, 100 left
80: refused, 100 left
-500: refused, 100 left
```

Then change the wishes to `{10, 0, 7}`, and check with your eyes that 83 are left at the end. (Before you check it with `try.py`, put the three old numbers back.)

::: hint
Question 2: how large can the number be, and can it be negative?
:::

::: solution
```c file=ex1.c
#include <stdbool.h>
#include <stdio.h>

#define MAX_AT_ONCE 10

static int left = 100;

static bool take(int wanted)
{
    if (wanted < 1 || wanted > MAX_AT_ONCE || wanted > left) {
        return false;
    }
    left -= wanted;
    return true;
}

int main(void)
{
    const int wishes[] = {30, 80, -500};

    for (int i = 0; i < 3; i++) {
        bool ok = take(wishes[i]);

        printf("%d: %s, %d left\n", wishes[i], ok ? "ok" : "refused", left);
    }
    return 0;
}
```

```output for=ex1.c
30: refused, 100 left
80: refused, 100 left
-500: refused, 100 left
```

Minus minus is plus: "taking" -500 tickets created 500 new ones. In a bank, this would be a very expensive missing check.
:::
:::

::: exercise 2 Complete the check at the border
A device receives settings as text, for example `heat=21`. Complete `parse_setting`. It accepts:

- a name of 1 to 8 small letters (`a` to `z`), then exactly one `=`
- then 1 to 3 digits, and nothing else: no sign, no spaces, nothing behind it
- a value from 5 to 30

Save the program as `ex2.c`. It should print `All tests passed.`

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct setting {
    char name[9];
    int value;
};

/* *s is changed only if the function returns true. */
static bool parse_setting(const char *text, struct setting *s)
{
    /* replace this first attempt. It accepts far too much. */
    return sscanf(text, "%8[a-z]=%d", s->name, &s->value) == 2;
}

int main(void)
{
    struct setting s = {"old", 1};

    assert(!parse_setting("", &s));
    assert(!parse_setting("=21", &s));
    assert(!parse_setting("heat", &s));
    assert(!parse_setting("heat=", &s));
    assert(!parse_setting("heat=-7", &s));
    assert(!parse_setting("heat= 21", &s));
    assert(!parse_setting("heat=21 ", &s));
    assert(!parse_setting("heat=21;reboot", &s));
    assert(!parse_setting("heat=0021", &s));
    assert(!parse_setting("heat=31", &s));
    assert(!parse_setting("heat=4", &s));
    assert(!parse_setting("Heat=21", &s));
    assert(!parse_setting("verylongname=21", &s));
    assert(strcmp(s.name, "old") == 0 && s.value == 1);
    assert(parse_setting("heat=21", &s));
    assert(strcmp(s.name, "heat") == 0 && s.value == 21);
    assert(parse_setting("maximum=030", &s));
    assert(strcmp(s.name, "maximum") == 0 && s.value == 30);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
Count the letters first, with a loop or with `strspn(text, "abcdefghijklmnopqrstuvwxyz")`. The same works for the digits.
:::

::: hint
At the end of the digits, there must be the `'\0'`. With at most three digits, the number cannot overflow, so you can calculate it yourself. Write into `*s` only at the very end.
:::

::: solution
```c file=ex2.c flags="-Wconversion -Wshadow"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct setting {
    char name[9];
    int value;
};

/* *s is changed only if the function returns true. */
static bool parse_setting(const char *text, struct setting *s)
{
    size_t letters = strspn(text, "abcdefghijklmnopqrstuvwxyz");

    if (letters < 1 || letters > 8 || text[letters] != '=') {
        return false;
    }

    const char *number = text + letters + 1;
    size_t digits = strspn(number, "0123456789");

    if (digits < 1 || digits > 3 || number[digits] != '\0') {
        return false;
    }

    int value = 0;

    for (size_t i = 0; i < digits; i++) {
        value = value * 10 + (number[i] - '0');
    }
    if (value < 5 || value > 30) {
        return false;
    }
    memcpy(s->name, text, letters);
    s->name[letters] = '\0';
    s->value = value;
    return true;
}

int main(void)
{
    struct setting s = {"old", 1};

    assert(!parse_setting("", &s));
    assert(!parse_setting("=21", &s));
    assert(!parse_setting("heat", &s));
    assert(!parse_setting("heat=", &s));
    assert(!parse_setting("heat=-7", &s));
    assert(!parse_setting("heat= 21", &s));
    assert(!parse_setting("heat=21 ", &s));
    assert(!parse_setting("heat=21;reboot", &s));
    assert(!parse_setting("heat=0021", &s));
    assert(!parse_setting("heat=31", &s));
    assert(!parse_setting("heat=4", &s));
    assert(!parse_setting("Heat=21", &s));
    assert(!parse_setting("verylongname=21", &s));
    assert(strcmp(s.name, "old") == 0 && s.value == 1);
    assert(parse_setting("heat=21", &s));
    assert(strcmp(s.name, "heat") == 0 && s.value == 21);
    assert(parse_setting("maximum=030", &s));
    assert(strcmp(s.name, "maximum") == 0 && s.value == 30);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

Notice the order: length, characters, value, and only then the copy.
:::
:::

::: exercise 3 Three holes in a mailbox
This program stores short messages. A request has the form `slot:text`, for example `2:hello`. There are 4 slots (0 to 3), and each has room for 7 characters and the `'\0'`. The program has three holes. Find them, repair them, and save it as `ex3.c`. Wrong requests are answered with `refused`. The output should be:

```
2:hello -> stored
9:far away -> refused
-1:below -> refused
1:much too long -> refused
3:100%s -> stored
[] [] [hello] [100%s]
```

```c file=ex3-starter.c starter drop="-Wall -Wextra"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char slots[4][8];

static bool store(const char *request)
{
    const char *colon = strchr(request, ':');

    if (colon == NULL) {
        return false;
    }
    int slot = atoi(request);

    if (slot > 3) {
        return false;
    }
    strcpy(slots[slot], colon + 1);
    return true;
}

int main(void)
{
    const char *requests[] = {"2:hello", "9:far away", "-1:below",
                              "1:much too long", "3:100%s"};

    for (int i = 0; i < 5; i++) {
        printf("%s -> %s\n", requests[i], store(requests[i]) ? "stored" : "refused");
    }
    for (int i = 0; i < 4; i++) {
        printf("[");
        printf(slots[i]);
        printf(i < 3 ? "] " : "]\n");
    }
    return 0;
}
```

::: hint
Go through the five questions: how long, how large, which characters? And look at how the slots are printed.
:::

::: hint
The slot is always one single digit, directly in front of the colon. So you do not need `atoi` at all.
:::

::: solution
```c file=ex3.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static char slots[4][8];

static bool store(const char *request)
{
    /* exactly one digit from 0 to 3, then the colon */
    if (request[0] < '0' || request[0] > '3' || request[1] != ':') {
        return false;
    }

    const char *text = request + 2;
    size_t length = strlen(text);
    int slot = request[0] - '0';

    if (length >= sizeof slots[0]) {
        return false;
    }
    memcpy(slots[slot], text, length + 1);
    return true;
}

int main(void)
{
    const char *requests[] = {"2:hello", "9:far away", "-1:below",
                              "1:much too long", "3:100%s"};

    for (int i = 0; i < 5; i++) {
        printf("%s -> %s\n", requests[i], store(requests[i]) ? "stored" : "refused");
    }
    for (int i = 0; i < 4; i++) {
        printf("[%s]%s", slots[i], i < 3 ? " " : "\n");
    }
    return 0;
}
```

```output for=ex3.c
2:hello -> stored
9:far away -> refused
-1:below -> refused
1:much too long -> refused
3:100%s -> stored
[] [] [hello] [100%s]
```

The three: a negative slot was accepted (CWE-787). The length of the text was not checked (CWE-787 again). And `printf(slots[i])` used a stranger's text as the format (CWE-134).
:::
:::

::: exercise 4 From an empty file
A simple way to send texts of any content is to put the length in front: `5:hello,`. First the number of characters, then a colon, the text, and a comma at the end. Several of them can follow each other directly: `5:hello,3:C17,`.

Write `ex4.c`. It gets one argument with such pieces, and prints each text in brackets. As soon as something is wrong, it prints one line on `stderr` and returns 1. Rules: the length has one or two digits. No `0` in front, except for the length 0 itself. At most 20 characters in a text.

```
$ ./ex4 "5:hello,0:,3:a,b,"
[hello]
[]
[a,b]
$ ./ex4 "5:hello,9:abc,"
[hello]
error at 8: shorter than it says
```

The other messages are `error at N: bad length` (no digits, a third digit, a 0 in front, larger than 20, or no colon) and `error at N: no comma`. N is the index at which the wrong piece begins. "Shorter than it says" means that fewer characters are left than the length claims.

::: hint
Walk through the text with an index `at`. For each piece: digits, colon, enough characters left, comma. Check in this order.
:::

::: hint
Compare the length with `strlen` of the rest *before* you touch the text. If the text reaches exactly to the end, the comma is missing.
:::

::: solution
```c file=ex4.c args="5:hello,9:abc," exit=1 flags="-Wconversion -Wshadow"
#include <stdio.h>
#include <string.h>

#define MAX_LENGTH 20

/* Prints one piece. Returns NULL if it is all right, and *used is its size.
   Otherwise, returns the reason. */
static const char *print_piece(const char *piece, size_t *used)
{
    size_t digits = strspn(piece, "0123456789");
    size_t length = 0;

    if (digits < 1 || digits > 2 || piece[digits] != ':') {
        return "bad length";
    }
    if (digits == 2 && piece[0] == '0') {
        return "bad length";
    }
    for (size_t i = 0; i < digits; i++) {
        length = length * 10 + (size_t)(piece[i] - '0');
    }
    if (length > MAX_LENGTH) {
        return "bad length";
    }

    const char *text = piece + digits + 1;

    if (strlen(text) < length) {
        return "shorter than it says";
    }
    if (text[length] != ',') {
        return "no comma";
    }
    printf("[%.*s]\n", (int)length, text);
    *used = digits + 1 + length + 1;
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: ex4 TEXT\n");
        return 1;
    }

    size_t at = 0;

    while (argv[1][at] != '\0') {
        size_t used = 0;
        const char *reason = print_piece(argv[1] + at, &used);

        if (reason != NULL) {
            fprintf(stderr, "error at %zu: %s\n", at, reason);
            return 1;
        }
        at += used;
    }
    return 0;
}
```

```output for=ex4.c
[hello]
error at 8: shorter than it says
```

```output for=ex4.c args="5:hello,0:,3:a,b," exit=0
[hello]
[]
[a,b]
```

```output for=ex4.c args="2:ab" exit=1
error at 0: no comma
```

```output for=ex4.c args="1:x,02:ab," exit=1
[x]
error at 4: bad length
```

This format exists: it is called *netstring*, and was described by Daniel Bernstein in 1997. The receiver knows the length before the first character, and so it can refuse something that is too long at once.
:::
:::

::: challenge 5 A door that keeps its secrets
Write `ex5.c` with two functions, and test them in `main`:

1. `static bool same_secret(const char *a, const char *b, size_t size)` compares `size` bytes. It always looks at *all* of them, so that its duration does not tell how many were right. (Idea: collect all differences with `^` and `|`, and look at the result only at the end.)
2. `static bool door_try(struct door *d, const char *code, int now)` checks a code with 4 characters, prints one of the lines below, and returns true if the door opens. After 3 wrong codes in a row, the door does not even look at codes for 60 seconds. If it is wrong again after that, it is closed for 120 seconds at once, then for 240, and so on, up to at most 3600. A right code sets everything back. `now` is the time in seconds.

The right code is `7319`. `main` tries these pairs of time and code: `0 1111`, `1 2222`, `2 3333`, `3 7319`, `62 4444`, `100 7319`, `182 7319`, `183 0000`. A code whose length is not 4 is wrong. The output:

```
0 1111: wrong
1 2222: wrong
2 3333: wrong, closed until 62
3 7319: closed until 62
62 4444: wrong, closed until 182
100 7319: closed until 182
182 7319: open
183 0000: wrong
```

::: hint
The structure needs three numbers: how many wrong codes in a row, until when the door is closed, and how long the next pause will be.
:::

::: hint
`unsigned char difference = 0;` and in the loop `difference |= a[i] ^ b[i];` (with the right casts). At the end, it is 0 only if all bytes were equal.
:::

::: solution
```c file=ex5.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CODE_LENGTH     4
#define FREE_TRIES      3
#define FIRST_PAUSE_S  60
#define LONGEST_S    3600

struct door {
    const char *code;
    int wrong;              /* in a row */
    int closed_until;       /* s */
    int pause;              /* s, for the next time */
};

/* Always looks at all bytes, so its duration tells nothing. */
static bool same_secret(const char *a, const char *b, size_t size)
{
    unsigned int difference = 0;

    for (size_t i = 0; i < size; i++) {
        difference |= (unsigned int)((unsigned char)a[i] ^ (unsigned char)b[i]);
    }
    return difference == 0;
}

static bool door_try(struct door *d, const char *code, int now)
{
    printf("%d %s: ", now, code);
    if (now < d->closed_until) {
        printf("closed until %d\n", d->closed_until);
        return false;
    }
    if (strlen(code) == CODE_LENGTH && same_secret(code, d->code, CODE_LENGTH)) {
        d->wrong = 0;
        d->pause = FIRST_PAUSE_S;
        printf("open\n");
        return true;
    }
    d->wrong++;
    printf("wrong");
    if (d->wrong >= FREE_TRIES) {
        d->closed_until = now + d->pause;
        d->pause = d->pause * 2 < LONGEST_S ? d->pause * 2 : LONGEST_S;
        printf(", closed until %d", d->closed_until);
    }
    printf("\n");
    return false;
}

int main(void)
{
    static const struct {
        int now;
        const char *code;
    } tries[] = {
        {0, "1111"}, {1, "2222"}, {2, "3333"}, {3, "7319"},
        {62, "4444"}, {100, "7319"}, {182, "7319"}, {183, "0000"},
    };
    struct door d = {.code = "7319", .pause = FIRST_PAUSE_S};

    for (size_t i = 0; i < sizeof tries / sizeof tries[0]; i++) {
        door_try(&d, tries[i].code, tries[i].now);
    }
    return 0;
}
```

```output for=ex5.c
0 1111: wrong
1 2222: wrong
2 3333: wrong, closed until 62
3 7319: closed until 62
62 4444: wrong, closed until 182
100 7319: closed until 182
182 7319: open
183 0000: wrong
```

With 10,000 possible codes and a pause of up to one hour, trying them all takes about a year. Without the pause, it is a matter of seconds. In a real device, the counter must survive a restart. Otherwise, one pulls out the plug after two attempts.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between CWE and CVE?
- [x] CWE is a kind of mistake, CVE is one case in one product :: Yes: the illness and the patient.
- [ ] CWE is for C, and CVE for all other languages :: Both are for every language.
- [ ] CVE is the newer version of CWE :: They have different tasks, and both are used today.
why: CWE-787 can happen to anybody. CVE-2014-0160 happened to OpenSSL.

Q: A message says: "I am 500 bytes long." What do you do with this number?
- [ ] Get 500 bytes of memory :: And if it says 4,000,000,000?
- [ ] Believe it, because it was sent by our own app :: Anybody can send bytes. Nobody has to use your app for it.
- [x] Compare it with what has arrived, and with a limit of your own :: Yes. It is only a claim.
why: A length from outside is a claim, and not a fact.

Q: Where should the program check whether a value from outside is allowed?
- [ ] In every function that uses it :: Then nobody can read the program, and one place is forgotten all the same.
- [x] At one place, where it enters the program :: Yes. Behind it, the program works with checked types.
- [ ] On the sender's side :: This is friendly to honest users. It does not stop anybody else.
why: One entrance, and no side door.

Q: A tool reports no weakness of the CERT rules. What do you know?
- [ ] The program is secure :: The tool knows only some rules, and no plan.
- [ ] Nothing, such tools are useless :: It has saved you from a few frequent mistakes.
- [x] It found none of those mistakes that it can recognise :: Yes, no more and no less.
why: In `show.c`, the tool saw `system`, but not that the name came from outside.

Q: Why must one not use `rand` for a secret code?
- [ ] It is too slow :: It is very fast.
- [x] Its numbers can be calculated in advance :: Yes. Whoever knows the start value knows all that follow.
- [ ] It returns only even numbers :: This is not true.
why: Take the random numbers of the system for this, such as `getrandom`.

Q: What does "defence in depth" mean?
- [ ] Checking the same thing five times :: Five times the same wall falls to the same attack.
- [x] Several different walls, so that one mistake is not yet a catastrophe :: Yes.
- [ ] Keeping the source code secret :: This helps for a few days at most.
why: You will overlook something. So plan for it.
```

## Summary [Core]

::: summary
- An attacker produces exactly the case that you forgot, as often as they want.
- Find the border of your program. Check everything there, once, and turn it into checked values.
- Five questions: how long, how large, which characters, how often, who?
- Say what is allowed, and refuse the rest. Do not repair bad input.
- A length from outside is a claim. Be careful with products that become a size.
- CWE: kinds of mistakes. CVE: single cases. CERT C: rules for security in C, free to read.
- Several walls: few entrances, checks, tools, compiler options, few rights, updates.
- No fixed passwords, no encryption of your own.

| You see | Think of |
|---|---|
| `count * size` in `malloc` | `calloc`, or a limit first |
| `system` with input | no shell, or only fixed texts |
| a file name from outside | a list of allowed characters |
| `printf(text)` | `printf("%s", text)` |
| `strcmp` or `memcmp` for a secret | compare all bytes in constant time |
| `clang-tidy -checks='cert-*'` | CERT rules that a tool can check |
:::

You can now protect a program against bad input. But how do you test what it does when the *hardware* behaves badly: a sensor that lies, or a bus that hangs? You cannot break a real one ten times a day. The next chapter shows how a program can take its place.
