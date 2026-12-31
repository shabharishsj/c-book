# Mocking hardware

In a hospital, there is a refrigerator for vaccines. They must not get warmer than 8 degrees for long. So a small device measures the temperature once a minute. If it has been too warm for ten minutes, a siren goes on, and the device sends a text message.

Does it work? One would have to pull out the plug, wait, throw away the vaccines, and check the telephone. And then once more with a broken sensor, and once more without a mobile network. Here is a whole year in the life of this device:

```c file=year.c with="fridge.c outside-fake.c" std=gnu17 flags="-Wconversion -Wshadow"
#include <stdio.h>

#include "fridge.h"
#include "outside-fake.h"

int main(void)
{
    struct fridge f = {0};

    outside_reset();
    for (int minute = 0; minute < 365 * 24 * 60; minute++) {
        int hour = minute / 60;

        outside.tenths = 50;                        /* 5.0 degrees */
        if (hour == 2000) {
            outside.tenths = 95;                    /* the door was open for an hour */
        }
        if (minute >= 300000 && minute < 300005) {
            outside.tenths = 120;                   /* only five minutes */
        }
        outside.now_s = (uint32_t)minute * 60;
        fridge_tick(&f);
    }
    printf("measured %d times\n", outside.reads);
    printf("messages: %d, the last one: \"%s\"\n", outside.messages, outside.last_message);
    return 0;
}
```

```output for=year.c
measured 525600 times
messages: 1, the last one: "too warm"
```

(You will see the other files in a moment. For now, only read what the loop does.) In hour 2000, the refrigerator is too warm for a whole hour, and there was one message. Later, it is too warm for only five minutes, and there was none. Both are right.

This took less than a second. There is no refrigerator, no sensor, no siren and no telephone. But the file `fridge.c`, which makes all the decisions, is the same one that will run in the real device. It just does not notice that the world around it is only *played*: imitated by a few lines of code.

::: goals
- Know the five kinds of stand-ins, and choose the right one
- Test time, failures and rare events in milliseconds
- Check with a mock whether a driver sends the right things in the right order
- Exchange a function that you cannot change, with the help of the linker
- Make sure that the played world behaves like the real one
:::

You have met the basic idea several times: a [fake sensor](12-05-unit-testing.md) behind a function pointer, the [chip on the PC](17-01-gpio.md), and a [fake bus](18-07-driver-layers.md) that fails at the third access. In this chapter, the pieces come together, with names, and with a warning.

## The border around the refrigerator [Core]

Everything begins with a border. What does the device need from the outside world? Four things:

```c file=outside.h
#ifndef OUTSIDE_H
#define OUTSIDE_H

#include <stdbool.h>
#include <stdint.h>

/* Everything that the refrigerator device needs from outside. */
bool outside_read(int *tenths);             /* tenths of a degree. false: no answer */
void outside_siren(bool on);
bool outside_message(const char *text);     /* false: no network */
uint32_t outside_now_s(void);               /* seconds since the start */

#endif
```

There are two files with these four functions. `outside-chip.c` belongs to the real device, and speaks to the sensor and the modem. `outside-fake.c` is for the tests. The build decides which one is linked, as in [Driver layers](18-07-driver-layers.md).

The time is also in this list. This is what makes the year above possible: the program never asks the real clock. It asks `outside_now_s`, and gets whatever we want.

Here is the part with the decisions:

```c file=fridge.h
#ifndef FRIDGE_H
#define FRIDGE_H

#include <stdbool.h>
#include <stdint.h>

#define TOO_WARM_TENTHS   80        /* 8.0 degrees */
#define ALARM_AFTER_S    600        /* too warm for so long */
#define SENSOR_FAILURES    3        /* in a row, then also an alarm */
#define MESSAGE_AGAIN_S   60        /* no network: try again after this */

/* Begin with {0}. */
struct fridge {
    uint32_t warm_since_s;
    uint32_t message_at_s;          /* the next try */
    int failures;                   /* of the sensor, in a row */
    bool is_warm;
    bool is_alarm;
    bool is_message_waiting;
};

/* Call this once a minute. */
void fridge_tick(struct fridge *f);

#endif
```

```c file=fridge.c std=gnu17 part flags="-Wconversion -Wshadow"
#include "fridge.h"

#include "outside.h"

/* Should there be an alarm now? */
static bool is_bad(struct fridge *f, uint32_t now)
{
    int tenths = 0;

    if (!outside_read(&tenths)) {
        f->failures++;
        return f->is_alarm || f->failures >= SENSOR_FAILURES;   /* never ends an alarm */
    }
    f->failures = 0;
    if (tenths <= TOO_WARM_TENTHS) {
        f->is_warm = false;
        return false;
    }
    if (!f->is_warm) {
        f->is_warm = true;
        f->warm_since_s = now;
    }
    return now - f->warm_since_s >= ALARM_AFTER_S;
}

void fridge_tick(struct fridge *f)
{
    uint32_t now = outside_now_s();
    bool was_alarm = f->is_alarm;

    f->is_alarm = is_bad(f, now);
    if (f->is_alarm != was_alarm) {
        outside_siren(f->is_alarm);
    }
    if (f->is_alarm && !was_alarm) {        /* one message for each alarm */
        f->is_message_waiting = true;
        f->message_at_s = now;
    }
    if (f->is_message_waiting && now >= f->message_at_s) {
        if (outside_message(f->failures > 0 ? "sensor broken" : "too warm")) {
            f->is_message_waiting = false;
        } else {
            f->message_at_s = now + MESSAGE_AGAIN_S;
        }
    }
}
```

And here is the played world. The test may change it at any time, and look into it:

```c file=outside-fake.h
#ifndef OUTSIDE_FAKE_H
#define OUTSIDE_FAKE_H

#include "outside.h"

struct outside {
    /* The test decides: */
    int tenths;
    uint32_t now_s;
    bool is_sensor_broken;
    bool is_network_down;
    /* The test looks at: */
    int reads;
    bool siren;
    int messages;                   /* really sent */
    int tries;                      /* also those that failed */
    char last_message[40];
};

extern struct outside outside;

void outside_reset(void);           /* call this before each test */

#endif
```

```c file=outside-fake.c std=gnu17 part flags="-Wconversion -Wshadow"
#include "outside-fake.h"

#include <stdio.h>

struct outside outside;

void outside_reset(void)
{
    outside = (struct outside){.tenths = 50};
}

bool outside_read(int *tenths)
{
    outside.reads++;
    if (outside.is_sensor_broken) {
        return false;
    }
    *tenths = outside.tenths;
    return true;
}

void outside_siren(bool on)
{
    outside.siren = on;
}

bool outside_message(const char *text)
{
    outside.tries++;
    if (outside.is_network_down) {
        return false;
    }
    outside.messages++;
    snprintf(outside.last_message, sizeof outside.last_message, "%s", text);
    return true;
}

uint32_t outside_now_s(void)
{
    return outside.now_s;
}
```

Now the rare cases are easy. (`check.h` is the small test tool from [Unit testing](12-05-unit-testing.md).)

```c file=check.h
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>

static int check_count = 0;
static int check_failures = 0;

/* Are the two whole numbers equal? Prints both if not. */
#define CHECK_INT(expected, actual) \
    do { \
        long long want_ = (expected); \
        long long got_ = (actual); \
        check_count++; \
        if (want_ != got_) { \
            check_failures++; \
            printf("%s:%d: %s is %lld, expected %lld\n", \
                   __FILE__, __LINE__, #actual, got_, want_); \
        } \
    } while (0)

/* At the end of main: return check_result("name"); */
static inline int check_result(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, check_count, check_failures);
    return check_failures == 0 ? 0 : 1;
}

#endif
```

```c file=test-fridge.c with="fridge.c outside-fake.c" std=gnu17 flags="-Wconversion -Wshadow"
#include <string.h>

#include "check.h"
#include "fridge.h"
#include "outside-fake.h"

/* Lets some minutes pass. */
static void minutes(struct fridge *f, int count)
{
    for (int i = 0; i < count; i++) {
        outside.now_s += 60;
        fridge_tick(f);
    }
}

static void test_exactly_ten_minutes(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.tenths = 81;
    minutes(&f, 10);                        /* first noticed 9 minutes ago */
    CHECK_INT(false, outside.siren);
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);
    CHECK_INT(1, outside.messages);
    minutes(&f, 500);
    CHECK_INT(1, outside.messages);         /* not one every minute */
    outside.tenths = 50;
    minutes(&f, 1);
    CHECK_INT(false, outside.siren);
}

static void test_no_network(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.tenths = 120;
    outside.is_network_down = true;
    minutes(&f, 30);
    CHECK_INT(true, outside.siren);         /* the siren does not wait for it */
    CHECK_INT(0, outside.messages);
    outside.is_network_down = false;
    minutes(&f, 30);
    CHECK_INT(1, outside.messages);
}

static void test_broken_sensor(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.is_sensor_broken = true;
    minutes(&f, 2);
    CHECK_INT(false, outside.siren);        /* this can happen */
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);
    CHECK_INT(0, strcmp(outside.last_message, "sensor broken"));
}

static void test_one_missing_answer_during_alarm(void)
{
    struct fridge f = {0};

    outside_reset();
    outside.tenths = 95;
    minutes(&f, 11);
    outside.is_sensor_broken = true;
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);         /* it must not become quiet */
    outside.is_sensor_broken = false;
    minutes(&f, 1);
    CHECK_INT(true, outside.siren);
    CHECK_INT(1, outside.messages);
}

int main(void)
{
    test_exactly_ten_minutes();
    test_no_network();
    test_broken_sensor();
    test_one_missing_answer_during_alarm();
    return check_result("fridge");
}
```

```output for=test-fridge.c
fridge: 14 checks, 0 failed
```

The test reads like a small story: "It is too warm, there is no network, thirty minutes pass. Then the network comes back." Try to do this with the real device before every new version. Nobody would. And so it would never be tested.

The last test has a history. In the first version of this chapter, a single missing answer switched the siren off, although it was still too warm. This was found only when the text was reviewed. Three tests had passed, because none of them combined the two cases. Now there is a fourth one, and this mistake cannot come back.

```quiz
Q: Why is the clock one of the functions in `outside.h`?
- [ ] Because the chip has no clock :: It has one. `outside-chip.c` asks it.
- [x] So that the test decides what time it is :: Yes. Ten minutes pass in no time, and always exactly the same.
- [ ] Because `time()` is not allowed in firmware :: It mostly does not exist there. But this is not the reason.
why: Time is an input like all others. If a function fetches it by itself, nobody can test it.
```

## Five kinds of stand-ins [Core]

In a film, there are different people who take the place of an actor: one for the light tests, one for the dangerous jump, one who can really play the piano. For tests, it is the same. The word for all of them is **test double**. Gerard Meszaros gave the five kinds their names, and you will find them in many books and tools:

| Name | What it does | In our example |
|---|---|---|
| **dummy** | nothing. It only has to be there, so that the program can be linked | an empty `outside_siren` in a test that is not about the siren |
| **stub** | gives the answers that the test has laid down before | `outside_read` delivers what the test wrote into `outside.tenths` |
| **spy** | also remembers how it was called | `outside_message` counts, and keeps the text |
| **fake** | really works, but in a simple way | a "flash chip" in an array: what one writes, one can read again |
| **mock** | is told by the test in advance *which calls must come*, and reports every difference | the bus in the next section |

One file often plays several of these roles. `outside-fake.c` is a stub for the temperature and a spy for the messages. In daily life, many people simply call such a file a "fake", or everything together a "mock". This does no harm, as long as you know the most important difference:

- With stub, spy and fake, the *test* looks at the **result** afterwards: is the siren on? Was there one message?
- A mock compares the whole **conversation** with a list: first this call, then that one, with exactly these values.

::: mental-model The flight simulator
A pilot does not learn in a real aircraft what to do if both engines fail. They sit in a simulator. The seat, the levers and the displays are real. Only the world outside of the window is played. The person at the control desk can order everything: fog, a bird, a fire in engine 2, ten times in one hour.

Your `fridge.c` is the pilot. For the pilot, everything looks as usual: it calls the same four functions as in the real device. What is behind them is played. The test sits at the control desk.

**Where this breaks down:** the simulator was compared with real flights for years, by experts. You wrote your fake yourself on one afternoon. If you have misunderstood the sensor, the fake has misunderstood it, too.
:::

## When the order matters: a mock [Core]

For the refrigerator, the order of the calls did not matter. For many drivers, it is everything. A flash chip on the [SPI bus](17-10-spi.md) changes its content only if it has received a permission directly before. The data sheet says:

1. Select the chip, send `0x06` ("allow changes"), release it. This permission is valid for *one* change.
2. To erase: select the chip, send `0x20` and three bytes with the address, release it.
   To write a byte: select the chip, send `0x02`, three bytes with the address, and the value, release it.

If the first step is missing, the chip ignores the second one, *without any error*. So the result does not help here: how should the test see that something is missing? It must check the conversation itself.

For this, we write down before the test which calls we expect. The mock compares each real call with the next line of the list:

```c file=spi.h
#ifndef SPI_H
#define SPI_H

#include <stdint.h>

void spi_select(void);
void spi_send(uint8_t byte);
void spi_release(void);

#endif
```

```c file=spi-mock.h
#ifndef SPI_MOCK_H
#define SPI_MOCK_H

#include "spi.h"

/* The expected conversation, for example "S 06 R".
   S: select, R: release, two hex digits: this byte is sent. */
void spi_expect(const char *conversation);

/* At the end: was everything as expected? If not, prints both conversations.
   Returns 1 if it was right, and otherwise 0. */
int spi_verify(void);

#endif
```

```c file=spi-mock.c part flags="-Wconversion -Wshadow"
#include "spi-mock.h"

#include <stdio.h>
#include <string.h>

static char expected[200];
static char actual[200];

void spi_expect(const char *conversation)
{
    snprintf(expected, sizeof expected, "%s", conversation);
    actual[0] = '\0';
}

static void note(const char *what)
{
    size_t used = strlen(actual);

    snprintf(actual + used, sizeof actual - used, "%s%s", used > 0 ? " " : "", what);
}

void spi_select(void)
{
    note("S");
}

void spi_release(void)
{
    note("R");
}

void spi_send(uint8_t byte)
{
    char hex[3];

    snprintf(hex, sizeof hex, "%02X", byte);
    note(hex);
}

int spi_verify(void)
{
    if (strcmp(expected, actual) == 0) {
        return 1;
    }
    printf("  expected: %s\n", expected);
    printf("  got:      %s\n", actual);
    return 0;
}
```

This mock is as simple as possible: it writes the conversation down as a text, and compares the two texts at the end. Larger mocks stop at the first wrong call, and can also give answers. The idea is the same.

And here is the driver, together with its test. Somebody has added a function to it in a hurry:

```c file=flash.h
#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

void flash_erase_sector(uint32_t address);
void flash_write_byte(uint32_t address, uint8_t value);

#endif
```

```c file=flash.c part flags="-Wconversion -Wshadow"
#include "flash.h"

#include "spi.h"

static void allow_writing(void)
{
    spi_select();
    spi_send(0x06);
    spi_release();
}

static void send_address(uint32_t address)
{
    spi_send((uint8_t)(address >> 16));         /* the highest byte first */
    spi_send((uint8_t)(address >> 8));
    spi_send((uint8_t)address);
}

void flash_erase_sector(uint32_t address)
{
    allow_writing();
    spi_select();
    spi_send(0x20);
    send_address(address);
    spi_release();
}

void flash_write_byte(uint32_t address, uint8_t value)
{
    spi_select();
    spi_send(0x02);
    send_address(address);
    spi_send(value);
    spi_release();
}
```

```c file=test-flash.c with="flash.c spi-mock.c" broken exit=1
#include <stdio.h>

#include "flash.h"
#include "spi-mock.h"

int main(void)
{
    int right = 0;

    printf("erase:\n");
    spi_expect("S 06 R S 20 01 20 00 R");
    flash_erase_sector(0x012000);
    right += spi_verify();

    printf("write:\n");
    spi_expect("S 06 R S 02 01 20 05 5A R");
    flash_write_byte(0x012005, 0x5A);
    right += spi_verify();

    printf("%d of 2 right\n", right);
    return right == 2 ? 0 : 1;
}
```

```output for=test-flash.c
erase:
write:
  expected: S 06 R S 02 01 20 05 5A R
  got:      S 02 01 20 05 5A R
1 of 2 right
```

Compare the two lines: `S 06 R` is missing at the beginning. `flash_write_byte` has forgotten the permission. On the real chip, nothing at all would have happened: no error, and no new value. One would only notice this much later, when the value is read again. And then one would first search in the wrong place, in the reading.

The expected lines come from the *data sheet*, and not from the driver. This is important. If you copy them from the output of the driver, the test only says: "The driver does what it does."

## Exchanging a function that you cannot change [Core]

What if the code has no border? This old function calls `time` directly, and you may not change it:

```c file=greeting.c part flags="-Wconversion -Wshadow"
#include <time.h>

const char *greeting(void);

const char *greeting(void)
{
    time_t now = time(NULL);
    const struct tm *t = gmtime(&now);

    if (t == NULL) {
        return "hello";
    }
    return t->tm_hour < 12 ? "good morning" : "good afternoon";
}
```

The linker can help. With the option `--wrap=time`, it redirects every call: whoever calls `time` ends up in a function with the name `__wrap_time`. The original can still be reached, under the name `__real_time`.

```c file=test-greeting.c with="greeting.c" flags="-Wl,--wrap=time"
#include <stdio.h>
#include <time.h>

const char *greeting(void);
time_t __wrap_time(time_t *result);     /* takes the place of time */

static time_t played_time;

time_t __wrap_time(time_t *result)
{
    if (result != NULL) {
        *result = played_time;
    }
    return played_time;
}

int main(void)
{
    played_time = 8 * 3600;             /* 1 January 1970, 8:00 */
    printf("%s\n", greeting());
    played_time = 20 * 3600;
    printf("%s\n", greeting());
    return 0;
}
```

```output for=test-greeting.c
good morning
good afternoon
```

On the command line, it looks like this: `gcc -std=c17 test-greeting.c greeting.c -Wl,--wrap=time -o test`.

(`-Wl,` means: what comes after the comma is an option for the linker. It is an option of the GNU linker and those that imitate it. The linker on a Mac does not have it.) With the same trick, one can let `malloc` fail in a library, or let `fwrite` report a full disk.

Use it as an emergency exit. For your own code, a border such as `outside.h` is better, because everybody can see it. Which way fits when? ("Two at the same time" means, for example, two sensors with the same driver, one real and one played.)

```flow alt="Do you want to replace something? Can you change the code? If no, use the linker with wrap. If yes: are several of the same kind needed at once? If yes, function pointers. If no, a header and two source files."
Can you change the code? -no-> Linker: `--wrap`
Can you change the code? -yes-> Two at the same time?
Two at the same time? -yes-> Function pointers
Two at the same time? -no-> One header, two `.c` files [good]
```

## The fake that lies [Core]

::: bug-story The mirror that was perfectly wrong
In April 1990, the space telescope Hubble was brought into orbit. The first pictures were blurred. The surface of the large mirror had been polished with extreme care, but to a slightly wrong shape. How could nobody notice this?

1. While polishing, the company that made the mirror had to compare the mirror again and again with the desired shape. For this, it used a special measuring device made of mirrors and a lens. It was so exact that everybody trusted it completely.
2. When this device was assembled, its lens was put in the wrong place, about 1.3 millimetres too far away. So the device showed "perfect" for a shape that was wrong.
3. The mirror was polished until the device showed "perfect". It was now exactly as wrong as the device.
4. There were two other, simpler measuring devices. *Both showed that something was not right.* But they were considered less exact. So people decided that the simple ones were wrong, and went on.

The report of NASA about it says that nobody had checked the measuring device itself after it was assembled. In 1993, astronauts flew there and built in a correction, a bit like glasses, and since then Hubble has sent wonderful pictures.
:::

Your fake is such a measuring device. If it is wrong, your program will be adapted to it until everything is "perfect". And every test passes. How do you protect yourself?

**Let the same test run against both.** Write a test that uses only the border, and does not know what is behind it. This is called a **contract test**. Let it run against the fake every day on the PC. And let it run against the real hardware from time to time.

Here, the "real" one is a small memory for numbers, stored in files. The fake one is an array:

```c file=store.h
#ifndef STORE_H
#define STORE_H

#include <stdbool.h>

#define STORE_SLOTS 4

/* false if the slot does not exist, or if nothing was ever written there. */
bool store_read(int slot, int *value);
bool store_write(int slot, int value);

#endif
```

```c file=store-real.c part flags="-Wconversion -Wshadow"
#include "store.h"

#include <stdio.h>

static bool file_name(int slot, char *name, size_t size)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    snprintf(name, size, "slot-%d.txt", slot);
    return true;
}

bool store_read(int slot, int *value)
{
    char name[20];

    if (!file_name(slot, name, sizeof name)) {
        return false;
    }

    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return false;
    }

    bool ok = fscanf(file, "%9d", value) == 1;

    fclose(file);
    return ok;
}

bool store_write(int slot, int value)
{
    char name[20];

    if (!file_name(slot, name, sizeof name)) {
        return false;
    }

    FILE *file = fopen(name, "w");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%d\n", value) > 0;

    return fclose(file) == 0 && ok;
}
```

```c file=store-fake.c part flags="-Wconversion -Wshadow"
#include "store.h"

static int values[STORE_SLOTS];

bool store_read(int slot, int *value)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    *value = values[slot];
    return true;
}

bool store_write(int slot, int value)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    values[slot] = value;
    return true;
}
```

```c file=contract.c with="store-real.c" flags="-Wconversion -Wshadow"
#include "check.h"
#include "store.h"

/* What everybody may expect from a store, whatever is behind it. */
int main(void)
{
    int value = -1;

    CHECK_INT(false, store_read(2, &value));        /* nothing there yet */
    CHECK_INT(true, store_write(1, 215));
    CHECK_INT(true, store_read(1, &value));
    CHECK_INT(215, value);
    CHECK_INT(true, store_write(1, -5));            /* write over it */
    CHECK_INT(true, store_read(1, &value));
    CHECK_INT(-5, value);
    CHECK_INT(false, store_write(4, 1));
    CHECK_INT(false, store_read(-1, &value));
    return check_result("contract");
}
```

```output for=contract.c
contract: 9 checks, 0 failed
```

This was the real one, with files. Now both, one after the other:

```console
$ gcc -std=c17 -Wall -Wextra -Wpedantic contract.c store-real.c -o real
$ gcc -std=c17 -Wall -Wextra -Wpedantic contract.c store-fake.c -o fake
$ ./real
contract: 9 checks, 0 failed
$ ./fake
contract.c:9: store_read(2, &value) is 1, expected 0
contract: 9 checks, 1 failed
```

The fake is friendlier than the real one. If one reads an empty slot, the real one says "there is nothing", and the fake one delivers a 0. A thermostat that was tested only with the fake would perhaps never handle the very first start, when nothing has been stored yet. Every single customer would meet this case on the first day. (The cure: an array `bool is_written[STORE_SLOTS]` in the fake.)

::: tip Record the reality
The best answers for a fake come from the real device. Let it run once, and store everything that the sensor delivers: with its noise, its gaps and its strange values. Later, play this file back in the test. If a customer has a problem that nobody can explain, ask for such a recording. Then you can repeat their day on your desk as often as you like. Exercise 5 does this.
:::

::: in-firmware What always needs the real board
Even the best fake says nothing about: the timing in microseconds, noise and voltage, the mistakes of the chip itself, interrupts that come at the worst moment, or whether you have understood the data sheet. For this, there is the [test on real hardware](20-05-automatic-testing.md), the topic of the next chapter. A good plan looks like a pyramid, broad at the bottom and narrow at the top: hundreds of fast tests on the PC, some in the emulator, and a few on the board.
:::

## Mistakes everyone makes [Core]

::: mistake A test that tests the stub
```c file=nothing.c broken
/* BROKEN - do not copy */
#include <assert.h>
#include <stdio.h>

/* a stub: always 21.5 degrees */
static int read_tenths(void)
{
    return 215;
}

/* the function that should be tested */
static int read_fahrenheit_tenths(void)
{
    return read_tenths() * 9 / 5 + 32;          /* wrong: 32 degrees are 320 tenths */
}

int main(void)
{
    int tenths = read_tenths();

    assert(tenths == 215);
    (void)read_fahrenheit_tenths();
    printf("All tests passed.\n");
    return 0;
}
```

```output for=nothing.c
All tests passed.
```

**What you see:** "All tests passed." The function is wrong: 21.5 °C are 70.7 °F, so 707 tenths. It delivers 419.

**Why:** the test checks that the stub returns what one has written into the stub two lines above. The real function is called, but nobody looks at its result.

**Fixed:** `assert(read_fahrenheit_tenths() == 707);`

**How to avoid it:** break the real function on purpose. Does the test fail now? If not, it tests nothing. This takes ten seconds, and is worth doing for every new test.
:::

Some shorter ones:

- **The fake is not set back.** The first test breaks the sensor, and the second one fails for no reason. Call `outside_reset()` at the beginning of *each* test.
- **A mock for everything.** If the test writes down every single call, it breaks with every harmless change. Then people soon correct the test without looking. Check the conversation only where the order matters, and otherwise the result.
- **The border is too close to the hardware.** If your fake takes the place of single registers, it has to imitate the whole chip. If it takes the place of `outside_read`, it needs three lines. So put the border as far away from the hardware as possible. Only the code that you want to test must still be on your side.
- **A fake with much logic.** If it has 500 lines, it needs tests of its own. Mostly, a simpler one is enough.

::: wondering
**Is this not cheating? The real device was never tested.** The *decisions* of the real device were tested, and very thoroughly. What is missing is the thin layer below, `outside-chip.c`. It needs its own tests on the board. But it is small, it hardly contains an `if`, and it changes rarely.

**Are there ready-made tools?** Yes. *CMock* reads a header, and writes the mocks for it by itself. It belongs to the test tool *Unity*. *CMocka* and the small *fff* ("fake function framework") are also well known. For small projects, a hand-written fake is mostly easier to understand.

**Do I write the fake before the driver?** Often, yes. Then you can finish and test the application weeks before the hardware is on your table. In companies, this is often the main reason for writing fakes.
:::

## Doubles with weak functions [Deeper]

There is one more way to replace a function, with the attribute `weak`, which you know from the [startup code](16-08-startup-code.md). A weak function is only a suggestion: if there is a normal one with the same name anywhere, the linker takes that. So the program can bring along a real function, and a test can replace it without any special option:

```c file=weak.c std=gnu17 part
#include <stdio.h>

int sensor(void);
void show(void);

__attribute__((weak)) int sensor(void)
{
    return -999;                /* the real one would ask the hardware */
}

void show(void)
{
    printf("%d\n", sensor());
}
```

```c file=test-weak.c std=gnu17 with="weak.c"
int sensor(void);
void show(void);

int sensor(void)
{
    return 42;
}

int main(void)
{
    show();
    return 0;
}
```

```output for=test-weak.c
42
```

It is comfortable, but dangerous: if somebody makes a typing mistake in the name of the replacement, the linker says nothing, and quietly takes the original.

## What --wrap does not see [Expert]

The linker connects the calls in one object file with functions from another one ([Symbols and linking](09-04-symbols-and-linking.md)). Only such connections can be redirected by `--wrap`. From this follow three limits:

- If the function is defined in the same `.c` file as the call, the linker has nothing to connect. The call is not redirected.
- If the compiler has put the function directly into the caller, or replaced it by something else (for `strlen("abc")`, it simply writes 3), there is no call at all. For tests, one can prevent this with `-O0` and `-fno-builtin`, which forbids such replacements.
- With `-flto` (optimising all files together while linking), it depends on the version of the tools. Build the tests without it.

## Exercises [Core]

Save your answers in `my-work/20-04/`, and check them from there with
`python3 ../../tools/try.py 20-04 1`.

::: exercise 1 Predict, then play another world
A lamp should be on from 20:00 until 6:00. The clock is a stub. What does this program print?

```c file=ex1-start.c
#include <stdbool.h>
#include <stdio.h>

static int played_hour;

static int clock_hour(void)             /* takes the place of the real clock */
{
    return played_hour;
}

static bool lamp_wanted(void)
{
    return clock_hour() >= 20 && clock_hour() < 6;
}

int main(void)
{
    int hours_on = 0;

    for (played_hour = 0; played_hour < 24; played_hour++) {
        if (lamp_wanted()) {
            hours_on++;
        }
    }
    printf("on for %d hours\n", hours_on);
    return 0;
}
```

```output for=ex1-start.c predict
on for 0 hours
```

Because one can play all 24 hours at once, the mistake is found immediately. Repair `lamp_wanted`, and save the program as `ex1.c`. It should print `on for 10 hours`.

::: hint
Can an hour be at least 20 *and* below 6?
:::

::: solution
```c file=ex1.c
#include <stdbool.h>
#include <stdio.h>

static int played_hour;

static int clock_hour(void)             /* takes the place of the real clock */
{
    return played_hour;
}

static bool lamp_wanted(void)
{
    int hour = clock_hour();

    return hour >= 20 || hour < 6;
}

int main(void)
{
    int hours_on = 0;

    for (played_hour = 0; played_hour < 24; played_hour++) {
        if (lamp_wanted()) {
            hours_on++;
        }
    }
    printf("on for %d hours\n", hours_on);
    return 0;
}
```

```output for=ex1.c
on for 10 hours
```

The solution also asks the clock only *once*. With a real clock, a new hour could begin between two calls. This is a mistake that a stub with a fixed answer never shows.
:::
:::

::: exercise 2 Complete the fake
A pump may only run if there is water in the tank. `pump_control` is finished. Complete the two functions of the fake, so that the test passes: the tank loses 1 litre for each second in which the pump runs, and never gets below 0. Save the program as `ex2.c`. It should print `All tests passed.`

```c file=ex2-starter.c starter
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* ---- the border ---- */
int tank_litres(void);
void pump_switch(bool on);

/* ---- the program ---- */
static void pump_control(bool is_wanted)
{
    pump_switch(is_wanted && tank_litres() > 5);
}

/* ---- the fake ---- */
static struct {
    int litres;
    bool is_pump_on;
    int switched;               /* how often the pump was changed */
} world;

/* One second passes in the played world. */
static void world_second(void)
{
    /* your code here */
}

int tank_litres(void)
{
    return world.litres;
}

/* Counts only real changes: on to off, or off to on. */
void pump_switch(bool on)
{
    /* your code here */
    (void)on;
}

int main(void)
{
    world.litres = 20;
    for (int second = 0; second < 100; second++) {
        pump_control(true);
        world_second();
    }
    assert(world.litres == 5);
    assert(!world.is_pump_on);
    assert(world.switched == 2);

    world.litres = 0;
    world.is_pump_on = true;            /* somebody holds the switch */
    world_second();
    assert(world.litres == 0);
    printf("All tests passed.\n");
    return 0;
}
```

::: hint
In `pump_switch`: only if `on` is different from the present state, count, and store the new one.
:::

::: solution
```c file=ex2.c
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* ---- the border ---- */
int tank_litres(void);
void pump_switch(bool on);

/* ---- the program ---- */
static void pump_control(bool is_wanted)
{
    pump_switch(is_wanted && tank_litres() > 5);
}

/* ---- the fake ---- */
static struct {
    int litres;
    bool is_pump_on;
    int switched;               /* how often the pump was changed */
} world;

/* One second passes in the played world. */
static void world_second(void)
{
    if (world.is_pump_on && world.litres > 0) {
        world.litres--;
    }
}

int tank_litres(void)
{
    return world.litres;
}

/* Counts only real changes: on to off, or off to on. */
void pump_switch(bool on)
{
    if (on != world.is_pump_on) {
        world.switched++;
        world.is_pump_on = on;
    }
}

int main(void)
{
    world.litres = 20;
    for (int second = 0; second < 100; second++) {
        pump_control(true);
        world_second();
    }
    assert(world.litres == 5);
    assert(!world.is_pump_on);
    assert(world.switched == 2);

    world.litres = 0;
    world.is_pump_on = true;            /* somebody holds the switch */
    world_second();
    assert(world.litres == 0);
    printf("All tests passed.\n");
    return 0;
}
```

```output for=ex2.c
All tests passed.
```

This is a real fake: what the program does to the world changes what it measures next. With a stub that always says "20 litres", the pump would have run dry, and nobody would have noticed.
:::
:::

::: exercise 3 Repair the tests, not the program
`door_tick` is right: it closes the door after it has been open for 3 ticks. But this test program reports two failures. The mistakes are in the test and in the fake. Save the repaired version as `ex3.c`. It should print:

```
closes after 3: ok
stays closed: ok
person in the way: ok
```

```c file=ex3-starter.c starter
#include <stdbool.h>
#include <stdio.h>

/* the played world */
static bool is_open;
static bool is_person_there;
static int closed_count;

static void motor_close(void)
{
    is_open = false;
    closed_count++;
}

/* the program: right as it is */
static int open_ticks;

static void door_tick(void)
{
    if (!is_open || is_person_there) {
        open_ticks = 0;
        return;
    }
    open_ticks++;
    if (open_ticks == 3) {
        motor_close();
        open_ticks = 0;
    }
}

static void reset(void)
{
    is_open = true;
    is_person_there = false;
}

static void ticks(int count)
{
    for (int i = 0; i < count; i++) {
        door_tick();
    }
}

static void report(const char *name, bool ok)
{
    printf("%s: %s\n", name, ok ? "ok" : "FAILED");
}

int main(void)
{
    reset();
    ticks(3);
    report("closes after 3", !is_open && closed_count == 1);

    reset();
    is_open = false;
    ticks(10);
    report("stays closed", closed_count == 0);

    is_person_there = true;
    ticks(10);
    report("person in the way", is_open && closed_count == 0);
    return 0;
}
```

::: hint
What is still in `closed_count` when the second test begins?
:::

::: hint
And in which state is the door when the third test begins? What is missing at its start?
:::

::: solution
```c file=ex3.c
#include <stdbool.h>
#include <stdio.h>

/* the played world */
static bool is_open;
static bool is_person_there;
static int closed_count;

static void motor_close(void)
{
    is_open = false;
    closed_count++;
}

/* the program: right as it is */
static int open_ticks;

static void door_tick(void)
{
    if (!is_open || is_person_there) {
        open_ticks = 0;
        return;
    }
    open_ticks++;
    if (open_ticks == 3) {
        motor_close();
        open_ticks = 0;
    }
}

static void reset(void)
{
    is_open = true;
    is_person_there = false;
    closed_count = 0;
    open_ticks = 0;             /* the program has a memory, too */
}

static void ticks(int count)
{
    for (int i = 0; i < count; i++) {
        door_tick();
    }
}

static void report(const char *name, bool ok)
{
    printf("%s: %s\n", name, ok ? "ok" : "FAILED");
}

int main(void)
{
    reset();
    ticks(3);
    report("closes after 3", !is_open && closed_count == 1);

    reset();
    is_open = false;
    ticks(10);
    report("stays closed", closed_count == 0);

    reset();
    is_person_there = true;
    ticks(10);
    report("person in the way", is_open && closed_count == 0);
    return 0;
}
```

```output for=ex3.c
closes after 3: ok
stays closed: ok
person in the way: ok
```

Each test must be able to run alone, and in any order. Everything that has a memory is set back: the fake *and* the program. (That is why it is better if the program keeps its state in a structure, such as `struct fridge`. Then a new test takes a new one.)
:::
:::

::: exercise 4 From an empty file
Write `ex4.c` with a driver for a small display, and a spy that writes down the conversation. The display understands two kinds of bytes: a command is sent with `bus_send(true, byte)`, and a character with `bus_send(false, byte)`. So your spy is `static void bus_send(bool is_command, uint8_t byte)`.

`static void display_text(int row, int column, const char *text)` works like this:

1. The command for the place: `0x80` plus the column, for the second row also plus `0x40`. (Rows are 0 and 1, columns 0 to 15.)
2. Then each character of the text. What does not fit into the row of 16 is left out.
3. If row or column is wrong, nothing at all is sent.

The spy `bus_send` prints a command as `[80]` and a character as itself. `main` makes four calls: row 0 column 0 `Hello`, row 1 column 10 `21.5 degrees`, row 2 column 0 `no`, and row 0 column 15 `AB`. After each call, it prints a new line:

```
[80]Hello
[CA]21.5 d

[8F]A
```

::: hint
`printf("[%02X]", byte)` prints a command. Draw the row with its 16 places: how many are left from column 10?
:::

::: solution
```c file=ex4.c flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ROWS     2
#define COLUMNS 16

/* The spy: takes the place of the real bus. */
static void bus_send(bool is_command, uint8_t byte)
{
    if (is_command) {
        printf("[%02X]", byte);
    } else {
        printf("%c", byte);
    }
}

static void display_text(int row, int column, const char *text)
{
    if (row < 0 || row >= ROWS || column < 0 || column >= COLUMNS) {
        return;
    }
    bus_send(true, (uint8_t)(0x80 + row * 0x40 + column));
    for (int i = 0; text[i] != '\0' && column + i < COLUMNS; i++) {
        bus_send(false, (uint8_t)text[i]);
    }
}

int main(void)
{
    display_text(0, 0, "Hello");
    printf("\n");
    display_text(1, 10, "21.5 degrees");
    printf("\n");
    display_text(2, 0, "no");
    printf("\n");
    display_text(0, 15, "AB");
    printf("\n");
    return 0;
}
```

```output for=ex4.c
[80]Hello
[CA]21.5 d

[8F]A
```

Many small displays with two rows really work like this. If you ever connect one, you only have to replace `bus_send`.
:::
:::

::: challenge 5 Play back a recording
A customer reports: "The siren of our refrigerator howls for no reason." You receive a recording from their device. Each line contains the minute and the temperature in tenths of a degree, or `-` if the sensor did not answer.

Write `ex5.c`. It reads such a recording from the standard input, and applies these rules to it:

- If a value is above 80, and the first one above 80 since the last good value was at least 10 minutes ago, the siren goes on.
- After 3 missing answers in a row, it also goes on.
- A value of 80 or less switches it off. Then the counting begins again.
- One or two missing answers change nothing.

The minutes increase, but there may be gaps between them. Print every change of the siren, with the minute and the reason. At the end, print how many lines were read, and how many of them could not be understood. (Those are ignored, as if they were not there.)

For the input

```
0 50
1 95
6 -
11 96
12 70
13 -
14 -
15 -
16 oops
17 60
```

it prints:

```
11: on, too warm since 1
12: off
15: on, sensor silent
17: off
10 lines, 1 bad
```

::: hint
Divide it: one function understands a line, and a second one knows the rule and has its state in a structure. Then the second one can later run in the real device.
:::

::: hint
For a line: first try `sscanf(line, "%9d %9d%c", ...)`. This must return 3, and the character must be the `'\n'`. If not, try `sscanf(line, "%9d %1[-]%c", ...)`. Here, `%1[-]` reads exactly one character into an array of 2, and only if it is a `-`.
:::

::: solution
```c file=ex5.c input="0 50\n1 95\n6 -\n11 96\n12 70\n13 -\n14 -\n15 -\n16 oops\n17 60\n" flags="-Wconversion -Wshadow"
#include <stdbool.h>
#include <stdio.h>

#define LIMIT_TENTHS  80
#define ALARM_MINUTES 10
#define SILENT_LIMIT   3

struct sample {
    int minute;
    int tenths;
    bool is_missing;
};

/* Begin with {0}. */
struct siren {
    int warm_since;
    int missing;                /* in a row */
    bool is_warm;
    bool is_on;
};

static bool understand(const char *line, struct sample *s)
{
    char rest = '\0';
    char dash[2];

    *s = (struct sample){0};
    if (sscanf(line, "%9d %9d%c", &s->minute, &s->tenths, &rest) == 3) {
        return rest == '\n';
    }
    s->is_missing = true;
    return sscanf(line, "%9d %1[-]%c", &s->minute, dash, &rest) == 3 && rest == '\n';
}

static void siren_tick(struct siren *a, const struct sample *s)
{
    if (s->is_missing) {
        a->missing++;
        if (a->missing >= SILENT_LIMIT && !a->is_on) {
            a->is_on = true;
            printf("%d: on, sensor silent\n", s->minute);
        }
        return;
    }
    a->missing = 0;
    if (s->tenths <= LIMIT_TENTHS) {
        a->is_warm = false;
        if (a->is_on) {
            a->is_on = false;
            printf("%d: off\n", s->minute);
        }
        return;
    }
    if (!a->is_warm) {
        a->is_warm = true;
        a->warm_since = s->minute;
    }
    if (s->minute - a->warm_since >= ALARM_MINUTES && !a->is_on) {
        a->is_on = true;
        printf("%d: on, too warm since %d\n", s->minute, a->warm_since);
    }
}

int main(void)
{
    char line[100];
    struct siren siren = {0};
    int lines = 0;
    int bad = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct sample s;

        lines++;
        if (understand(line, &s)) {
            siren_tick(&siren, &s);
        } else {
            bad++;
        }
    }
    printf("%d lines, %d bad\n", lines, bad);
    return 0;
}
```

```output for=ex5.c stream=stdout
11: on, too warm since 1
12: off
15: on, sensor silent
17: off
10 lines, 1 bad
```

```output for=ex5.c stream=stdout input="0 81\n9 81\n10 80\n11 81\n20 81\n21 81\n"
21: on, too warm since 11
6 lines, 0 bad
```

With such a recording, you do not have to guess what happened at the customer's. You see it, as often as you want, and you can build the correction and play the same day once more.
:::
:::

## Quiz [Core]

```quiz
Q: What is the difference between a stub and a mock?
- [ ] A stub is for hardware, and a mock is for software :: Both are for everything that one wants to replace.
- [x] A stub gives fixed answers. A mock also checks whether the right calls come :: Yes: result against conversation.
- [ ] There is none :: In daily life, the words are mixed up. But the difference is useful.
why: Look at the result where you can, and at the conversation only where the order matters.

Q: A driver must send "allow writing" before each "erase". The chip reports no error if it is missing. How do you test this on the PC?
- [ ] With a stub that always says "fine" :: Then the test never fails.
- [ ] Not at all :: It is easy, once the calls are written down.
- [x] With a mock that compares the calls with the data sheet :: Yes. Only the conversation shows the mistake.
why: If no result betrays the mistake, you have to look at the calls.

Q: All tests with your fake pass. The real device fails at the first start. What is the most likely reason?
- [x] The fake behaves differently from the hardware :: Yes. The same test should run against both.
- [ ] The compiler for the chip is broken :: Possible, but very rare.
- [ ] Tests with fakes are useless :: They have found everything that the fake could play.
why: The fake contains your idea of the hardware, with all its misunderstandings.

Q: What did the measuring device of Hubble have in common with a wrong fake?
- [ ] Both were too expensive :: This was not the problem.
- [ ] Both were never used :: On the contrary, they were used all the time.
- [x] The work was adapted to it, until it said "perfect" :: Yes. And nobody checked the device itself.
why: Two independent checks that disagree are a gift. Find out which one is right.

Q: What does the linker option `--wrap=time` do?
- [x] Calls of `time` go to `__wrap_time` :: Yes, and the original is still there as `__real_time`.
- [ ] It makes the program run faster than real time :: Only the test decides which time it plays.
- [ ] It measures how long the program runs :: This is the task of the command `time` in the shell.
why: It is an emergency exit for code without a border.
```

## Summary [Core]

::: summary
- Put everything from outside behind a border: sensors, switches, messages, and also the time.
- Stub, spy and fake: the test looks at the result. Mock: the whole conversation is compared.
- Take the expected calls from the data sheet, and not from your driver.
- For code without a border that you cannot change: `--wrap`.
- A fake contains your misunderstandings. Let the same contract test run against the real one.
- Set everything back before each test. Break the program on purpose, and see whether the test notices.

| You want to test | Use |
|---|---|
| ten minutes, a year | a played clock |
| "the sensor does not answer" | a fake with a switch for it |
| "one message, not a hundred" | a spy that counts |
| the order on the bus | a mock with the expected calls |
| code that calls `time()` itself | `-Wl,--wrap=time` |
| a strange day at the customer's | play back a recording |
:::

You now have tests that run in milliseconds. But they help only if somebody really starts them, every time. The next chapter leaves this to a machine, and connects it to a real board as well.
