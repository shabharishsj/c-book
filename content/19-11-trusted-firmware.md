# Trusted firmware

The last two chapters have built a careful device. It checks a CRC before it starts a program. This finds every accident on the way. But what if somebody changes the program *on purpose*, for example an attacker who sends a manipulated update to a door lock? This program plays three updates:

```c file=forge.c std=gnu17
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct image {
    char program[32];
    uint32_t crc;
};

static uint32_t crc32(const void *data, size_t size)
{
    const unsigned char *p = data;
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < size; i++) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

/* The device. */
static void install(const struct image *image)
{
    bool good = image->crc == crc32(image->program, sizeof image->program);

    printf("%s: %s\n", image->program, good ? "installed" : "refused");
}

int main(void)
{
    struct image image = {.program = "open only with the right code"};

    image.crc = crc32(image.program, sizeof image.program);     /* the maker */
    install(&image);
    strcpy(image.program, "open for everybody");                /* the attacker */
    install(&image);
    image.crc = crc32(image.program, sizeof image.program);     /* knows CRC-32, too */
    install(&image);
    return 0;
}
```

```output for=forge.c predict
open only with the right code: installed
open for everybody: refused
open for everybody: installed
```

The first image comes from the maker, and it is installed. The second one has been changed, and the CRC notices it. The third one has been changed as well. But this time, the attacker has calculated the CRC anew. It is no secret how this works. You have written it yourself in [CRC](18-11-crc.md).

So the CRC answers the question "did it arrive without a mistake?". It does not answer the question "*who* has made it?". For this, one needs something that can be checked by everybody, but calculated by only one. This sounds impossible. But it exists, it is called a **digital signature**, and it is the basis of all trust in firmware.

::: goals
- Say what a hash is, and why a CRC is not a safe one
- Explain with small numbers how a signature works
- Sign and check a file with a real tool
- Follow the chain of trust from the first instruction to the application
- Name the attacks that remain even with a right signature
:::

## A fingerprint of a file [Core]

The first building block is a **hash function**. It turns data of any length into a number of fixed length, the *hash*. This is also what a CRC does. But a **cryptographic** hash function has three more properties:

1. From the hash, one cannot find the data.
2. If one knows some data, one cannot find *other* data with the same hash.
3. One cannot find any two different pieces of data with the same hash.

"Cannot" means here: it would take all computers in the world longer than anybody can wait. With a CRC-32, all three are easy. It was made against noise on a cable, not against people.

The most widely used one is **SHA-256**. Its result has 256 bits, so 32 bytes. It works with the same operations as your other programs: XOR, AND, adding, and moving bits in a circle (what falls out on the right comes in again on the left, see `turn`). Here it is completely, with less than 100 lines:

```c file=sha256.h
#ifndef SHA256_H
#define SHA256_H

#include <stddef.h>
#include <stdint.h>

enum { SHA256_SIZE = 32 };

void sha256(const void *data, size_t size, uint8_t hash[SHA256_SIZE]);

#endif
```

```c file=sha256.c part
#include <string.h>

#include "sha256.h"

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t turn(uint32_t x, int n)
{
    return x >> n | x << (32 - n);
}

/* Mixes 64 bytes into the state. */
static void mix(uint32_t state[8], const uint8_t block[64])
{
    uint32_t w[64];
    uint32_t s[8];

    for (int i = 0; i < 16; i++) {
        w[i] = (uint32_t)block[4 * i] << 24 | (uint32_t)block[4 * i + 1] << 16
               | (uint32_t)block[4 * i + 2] << 8 | block[4 * i + 3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t a = turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ w[i - 15] >> 3;
        uint32_t b = turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ w[i - 2] >> 10;

        w[i] = w[i - 16] + a + w[i - 7] + b;
    }
    memcpy(s, state, sizeof s);
    for (int i = 0; i < 64; i++) {
        uint32_t a = turn(s[4], 6) ^ turn(s[4], 11) ^ turn(s[4], 25);
        uint32_t b = turn(s[0], 2) ^ turn(s[0], 13) ^ turn(s[0], 22);
        uint32_t t1 = s[7] + a + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i];
        uint32_t t2 = b + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));

        memmove(s + 1, s, 7 * sizeof s[0]);
        s[4] += t1;
        s[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++) {
        state[i] += s[i];
    }
}

void sha256(const void *data, size_t size, uint8_t hash[SHA256_SIZE])
{
    uint32_t state[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                         0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    const uint8_t *p = data;
    uint8_t last[128] = {0};
    size_t rest = size % 64;
    size_t end = rest < 56 ? 64 : 128;
    uint64_t bits = (uint64_t)size * 8;

    for (size_t i = 0; i + 64 <= size; i += 64) {
        mix(state, p + i);
    }
    /* The rest, then a 1 bit, zeros, and the length in the last 8 bytes. */
    if (rest > 0) {
        memcpy(last, p + size - rest, rest);
    }
    last[rest] = 0x80;
    for (int i = 0; i < 8; i++) {
        last[end - 1 - (size_t)i] = (uint8_t)(bits >> 8 * i);
    }
    mix(state, last);
    if (end == 128) {
        mix(state, last + 64);
    }
    for (int i = 0; i < SHA256_SIZE; i++) {
        hash[i] = (uint8_t)(state[i / 4] >> (24 - 8 * (i % 4)));
    }
}
```

You need not understand each line. The structure is what matters. The data are divided into blocks of 64 bytes. `state` consists of eight numbers. For each block, `mix` stirs the 64 bytes into this state. Its last large loop does this 64 times in a slightly different way, so that in the end, each bit of the input influences every bit of the result. At the very end, the length is added, so that a text and the same text with zeros behind it have different hashes.

(The strange numbers in `K` and at the beginning of `state` are the digits behind the point of the square roots and cube roots of the first prime numbers. Everybody can calculate them again. If they were simply "any numbers", one would have to ask whether the inventors had chosen them so that they know a secret way in.)

```c file=hash.c with="sha256.c"
#include <stdio.h>
#include <string.h>

#include "sha256.h"

static void show(const char *text)
{
    uint8_t hash[SHA256_SIZE];

    sha256(text, strlen(text), hash);
    for (int i = 0; i < SHA256_SIZE; i++) {
        printf("%02x", hash[i]);
    }
    printf("  %s\n", text);
}

int main(void)
{
    show("open the door");
    show("open the doos");
    show("");
    return 0;
}
```

```output for=hash.c
d9838e1c9988b250a659061807ee71e85dad768230cece4ad0ef2e0e65f20403  open the door
42dd49e3cf457ab49cbb4636efd3dca24c0db7fc4b36ed951e4fb4f7c508b7f7  open the doos
e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855
```

In the first two lines, the texts differ in a single letter, and the hashes have nothing in common. The third line is the hash of nothing at all. Many programmers recognise it: if you see `e3b0c442...` somewhere, then somebody has probably calculated the hash of an empty file by mistake.

Is our function right? Linux has a tool for it:

```console
$ printf 'open the door' | sha256sum
d9838e1c9988b250a659061807ee71e85dad768230cece4ad0ef2e0e65f20403  -
```

It is the same number. In a product, you should not write such a function yourself, but take a tested library. Many chips also have a unit that calculates SHA-256 in hardware.

But a hash alone does not help yet. The attacker can calculate a new SHA-256 just as easily as a new CRC. What is missing is a secret.

## Two keys [Core]

In normal life, one and the same key closes and opens a door. For firmware, this would be bad. The device would have to contain the key with which images are signed. There are ten thousand devices, and it is enough if somebody opens *one* and reads its memory. Then this person can sign for all others.

So one uses *two* keys that belong together:

- The **private key** is secret. Only the maker has it. With it, one can *sign*.
- The **public key** may be known to everybody. It is in each device. With it, one can only *check*.

In real sizes, nobody can find the private key from the public one.

### With small numbers

How can this be possible? Here is the method RSA with numbers so small that you can check them with a pocket calculator. The maker has chosen three numbers: N = 3233, the public key 17, and the private key 2753. They have a strange relation:

**Take any number below 3233. Take it to the power of 2753, and the result to the power of 17, always only with the remainder of the division by 3233. Then you get the first number back.**

So "to the power of 17" undoes "to the power of 2753". Whoever knows only 17 and 3233 can undo, but cannot do the first step. (Why does this fit? 3233 is 53 × 61, two prime numbers. The maker has calculated 2753 from them. Whoever finds these two primes finds the private key, too. With 3233, this is easy, and you do it in the last exercise. With 600 digits, nobody can.)

```c file=toy.c with="sha256.c"
/* A TOY: the numbers are far too small. It only shows the idea. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sha256.h"

enum {
    N = 3233,                                   /* public */
    PUBLIC_KEY = 17,                            /* public: is in every device */
    PRIVATE_KEY = 2753                          /* secret: only the maker has it */
};

/* base to the power of exponent, and of this the remainder when divided by N. */
static uint32_t power(uint32_t base, uint32_t exponent)
{
    uint32_t result = 1;

    for (uint32_t i = 0; i < exponent; i++) {
        result = result * base % N;
    }
    return result;
}

/* The hash of the text, cut down to a number below N. */
static uint32_t small_hash(const char *text)
{
    uint8_t hash[SHA256_SIZE];

    sha256(text, strlen(text), hash);
    return ((uint32_t)hash[0] << 16 | (uint32_t)hash[1] << 8 | hash[2]) % N;
}

static uint32_t sign(const char *text)
{
    return power(small_hash(text), PRIVATE_KEY);
}

static bool verify(const char *text, uint32_t signature)
{
    return power(signature, PUBLIC_KEY) == small_hash(text);
}

int main(void)
{
    const char *good = "open only with the right code";
    const char *evil = "open for everybody";
    uint32_t signature = sign(good);

    printf("hash %u, signature %u\n", (unsigned int)small_hash(good), (unsigned int)signature);
    printf("device: signature to the power of %d gives %u\n", PUBLIC_KEY,
           (unsigned int)power(signature, PUBLIC_KEY));
    printf("%s: %s\n", good, verify(good, signature) ? "installed" : "refused");
    printf("%s: %s\n", evil, verify(evil, signature) ? "installed" : "refused");
    return 0;
}
```

```output for=toy.c
hash 3208, signature 493
device: signature to the power of 17 gives 3208
open only with the right code: installed
open for everybody: refused
```

Follow it line by line:

1. The maker calculates the hash of the program: 3208. (Here, it is cut down to a number below 3233.)
2. The maker takes it to the power of the private key. The result, 493, is the **signature**. It is sent along with the program.
3. The device calculates the hash of what it has received: 3208.
4. The device takes the signature to the power of the public key: also 3208. Both are equal, so the program is installed.

For the forged program, the hash is a different one, and the old signature does not fit it. The attacker would need a number that gives the new hash when it is taken to the power of 17. With such small numbers, one can try them all. With real ones, which have more than 600 digits, nobody can.

```flow alt="Signing at the maker: program, hash, with the private key a signature. Checking in the device: the program gives a hash, the signature with the public key gives a number, both must be equal."
Maker: hash of the program -> Maker: private key makes the signature
Maker: private key makes the signature -> Program and signature travel to the device
Program and signature travel to the device -> Do hash and signature fit together?
Do hash and signature fit together? -yes-> Install [good]
Do hash and signature fit together? -no-> Refuse [bad]
```

::: mental-model The king's seal
A king presses his ring into hot wax under each letter. Everybody in the country knows what the seal looks like, and can compare it. But only the king has the ring. So everybody can *check*, and only one can *sign*.

**Where this breaks down:** a seal of wax can be taken from one letter and glued under another. A digital signature cannot, because it is calculated from the *content*. It fits exactly one letter. And a good engraver could copy the ring after looking at the seal for a long time. From a public key, nobody can find the private one.
:::

### With a real tool

For real firmware, one uses a tested library and large keys. A popular method today is **Ed25519**. Its keys have only 32 bytes, and a signature 64. The tool `openssl` can do it on the command line:

```console
$ printf 'this is the firmware, version 5' > firmware.bin
$ openssl genpkey -algorithm ed25519 -out private.pem
$ openssl pkey -in private.pem -pubout -out public.pem
$ openssl pkeyutl -sign -inkey private.pem -rawin -in firmware.bin -out firmware.sig
$ wc -c firmware.sig
64 firmware.sig
$ openssl pkeyutl -verify -pubin -inkey public.pem -rawin -in firmware.bin -sigfile firmware.sig
Signature Verified Successfully
```

The first two commands with `openssl` create the pair of keys. This is done once in the life of a product. The third one signs, and the last one checks. Now somebody changes one digit:

```console continue
$ printf 'this is the firmware, version 6' > firmware.bin
$ openssl pkeyutl -verify -pubin -inkey public.pem -rawin -in firmware.bin -sigfile firmware.sig 2> /dev/null
Signature Verification Failure
```

(`2> /dev/null` hides a long technical message here.)

In a bootloader, the check is a call of a small library, such as TinyCrypt, Mbed TLS or Monocypher. It needs some 10 to 30 KB of flash, and on a Cortex-M3 up to some hundred milliseconds. The signature lies behind the program, and the public key is in the bootloader.

## The chain of trust [Core]

Now the bootloader refuses every strange application. But who checks the bootloader? If an attacker can replace it, all of its checks are gone.

So there must be a first piece that nobody can change. In many modern chips, the *manufacturer of the chip* has put a small program into a ROM that cannot be written to at all. It checks the bootloader. For this, it needs *your* public key. You burn it into the chip in your factory, into **fuses**. These are bits that can be written once and never again. (Fuses are expensive. So one often burns only the hash of the key. The key itself then lies beside the bootloader, and the ROM first checks whether it has the right hash.)

The bootloader checks the application. Each step starts the next one only if its signature is right. This is called **secure boot**. The first piece, the ROM together with the key in the fuses, is the **root of trust**:

```layers alt="The chain of trust from bottom to top: the ROM of the chip checks the bootloader with a key from the fuses. The bootloader checks the application with its own key. The application checks what comes over the network."
ROM of the chip | cannot be changed | checks the bootloader, with the key in the fuses
Bootloader | signed by you | checks the application
Application | signed by you | checks what comes from outside
```

A chain is only as strong as its first link. If your chip has no secure boot, you can come close to it: lock the sectors of the bootloader against writing, and switch on the read-out protection, so that a debug probe can no longer get in. This helps against attackers who come over the network. Somebody who has the device on the table and a lot of time gets further.

## What a signature does not prevent [Core]

::: mistake An old friend
**What you see:** version 4 has a known security hole. You have corrected it in version 5. All the same, devices are attacked through this hole.

**Why:** the attacker has sent *version 4* to the devices. Its signature is right, because you have signed it yourself, a year ago. A signature never expires.

**How to avoid it:** the device remembers the smallest version that is allowed, and refuses everything below. This is called **rollback protection**. (Do not confuse it with the rollback of the [last chapter](19-10-firmware-update.md). There, the device goes back by itself if a *new* version does not run.) The number goes up with the versions: when version 5 is installed, it becomes 5. But not too early! If version 5 does not run at all, the device must still be able to go back to 4. So one raises the number only when the new version has confirmed itself. On some chips, it is stored in fuses, so that nobody can lower it again.
:::

More things that remain:

| Attack | Remedy |
|---|---|
| the private key is stolen from the maker | keep it in a special device that signs but never gives the key away. Never in the source code, and never in Git |
| firmware for another model, rightly signed | the number of the product, *inside* the signed area |
| somebody reads your program on the way | this is not what a signature is for. *Encrypt* the image in addition: make it unreadable, so that only the device with the right key can read it |
| a mistake in the check itself | test it with wrong signatures, not only with right ones |
| a mistake in the program | a signature says who made it, not whether it is good |

The second row contains an important detail. The signature must cover *everything* that the device uses: the program, and also the header with version, product and size. (Only the signature itself stands outside, of course.) If only the program is signed, an attacker changes the version in the header.

::: fun-fact A number that should have been different each time
The PlayStation 3 started only programs that Sony had signed. In December 2010, at a congress in Berlin, a group with the name fail0verflow showed how it had opened this lock. Sony used a method called ECDSA for its signatures. It is considered safe. But it has one condition: for each signature, one needs a new secret random number.

Sony had always taken the same one.

This sounds harmless. But each signature is a kind of equation. It contains two unknowns: the private key, and the secret random number. One equation with two unknowns cannot be solved. But if the random number is the same in two signatures, one has *two* equations with the same two unknowns. This can be solved with the mathematics of school. The solution was the private key of Sony. From this moment on, everybody could sign programs that a PlayStation 3 accepted as genuine. And the fitting public key was in millions of devices that had already been sold.

No mathematics was broken. A single condition from the instructions had not been kept. This is the reason for the first rule of cryptography: *do not build it yourself*. Methods such as Ed25519 were also invented so that this mistake is no longer possible: they calculate the number from the message.
:::

::: tip Test with the wrong ones
Every test of an update begins with a right image. For the check of a signature, the *wrong* ones are more important. Try at least these: one bit of the program changed, one bit of the signature changed, a signature of only zeros, a signature from another key, an old version, another product, an image without any signature. Each of them must be refused. In several well-known cases, a device has accepted an image *without* a signature, because the check was simply skipped.
:::

::: in-firmware What the law says
For a long time, all of this was voluntary. This is changing. In the European Union, the *Cyber Resilience Act* applies to nearly all products with digital parts, fully from the end of 2027 on. It demands, among other things, that security holes are corrected with updates over years, and that updates are protected. Similar rules exist for radio devices and for cars. (This is only a rough overview. If you sell a device, read the present rules.)

So plan the update, the keys and the signature *before* the first device is sold. Later, it is impossible: the public key must already be in it.
:::

::: wondering
**Why does one sign the hash, and not the whole program?** The calculation with the large numbers is slow, and works only with numbers of a certain length. A hash is short, and stands for the whole program, because nobody can find a second program with the same hash.

**Is a password in the header not enough?** The device would have to know it, so it would be in every device. And everybody who records one update can see it.

**Can I use one secret key on both sides after all?** There is a method for this, HMAC: a hash over the key and the data. It is much faster and smaller. It is right if *both* sides can keep a secret, for example between two chips in the same housing, or if each single device has a key of its own. For firmware that goes to all devices, two keys are better.

**What about quantum computers?** If large ones are ever built, they could find the private key for RSA and Ed25519. New methods against this already exist (for example ML-DSA). Their signatures have some thousand bytes. For devices that are to run for 20 years, one begins to think about it today.
:::

## Two equations with the same number [Expert]

Here is the mistake from the story, with tiny numbers. In ECDSA, a signature consists of two numbers, `r` and `s`. `r` depends only on the random number `k`. And `s` is calculated like this, always with the remainder of the division by a prime number Q:

**s = (hash + secret × r) / k**

(Dividing means here: multiplying by the number that undoes it, the *inverse*.) In a real signature, `r` is calculated from `k` in a way that nobody can undo. Here, 29 is simply an invented number for it.

Now there are two signatures with the same `k`, and so also with the same `r`:

- s1 × k = hash1 + secret × r
- s2 × k = hash2 + secret × r

If one subtracts the first line from the second, `secret × r` disappears: (s2 − s1) × k = hash2 − hash1. All of these numbers are known, except for `k`. So one can calculate it. And with `k`, the first line contains only one unknown, the secret:

```c file=repeat.c
/* A TOY in the style of ECDSA, with tiny numbers. */
#include <stdio.h>

enum { Q = 101, SECRET = 73, R = 29 };          /* R belongs to the secret number k */

/* The number x for which a * x leaves the remainder 1 when divided by Q. */
static int inverse(int a)
{
    int x = 1;

    while (a * x % Q != 1) {
        x++;
    }
    return x;
}

static int sign(int hash, int k)
{
    return (hash + SECRET * R) % Q * inverse(k) % Q;
}

int main(void)
{
    int k = 44;                                 /* should be new each time, but is not */
    int h1 = 15;
    int h2 = 60;
    int s1 = sign(h1, k);
    int s2 = sign(h2, k);

    printf("public: h1 %d, s1 %d, h2 %d, s2 %d, r %d\n", h1, s1, h2, s2, R);

    /* The attacker: subtracting the two equations leaves only k. */
    int found_k = (h2 - h1 + Q) % Q * inverse((s2 - s1 + Q) % Q) % Q;
    int found_secret = ((s1 * found_k - h1) % Q + Q) % Q * inverse(R) % Q;

    printf("found: k %d, secret key %d\n", found_k, found_secret);
    return 0;
}
```

```output for=repeat.c
public: h1 15, s1 76, h2 60, s2 38, r 29
found: k 44, secret key 73
```

`inverse` tries out all numbers here. For real sizes, there is a quick method. So the attack takes less than a second, whatever the size of the key is.

And if one sees two signatures with the same `r`, one knows at once that the same `k` was used. This is how the group had noticed it.

## Exercises [Core]

Save your answers in `my-work/19-11/`.

::: exercise 1 Signing by hand
This program works as `toy.c`, but with even smaller numbers: N = 33, the public key 3, the private key 7. What does it print?

```c file=ex1.c std=gnu17
#include <stdio.h>

enum { N = 33, PUBLIC_KEY = 3, PRIVATE_KEY = 7 };

static int power(int base, int exponent)
{
    int result = 1;

    for (int i = 0; i < exponent; i++) {
        result = result * base % N;
    }
    return result;
}

int main(void)
{
    int hash = 5;
    int signature = power(hash, PRIVATE_KEY);

    printf("signature %d\n", signature);
    printf("back %d\n", power(signature, PUBLIC_KEY));
    printf("forged %d\n", power(signature + 1, PUBLIC_KEY));
    return 0;
}
```

::: hint
Always take the remainder at once: 5, then 5 × 5 = 25, then 25 × 5 = 125, and 125 % 33 = 26, and so on.
:::

::: solution
```output for=ex1.c
signature 14
back 5
forged 9
```

5 to the power of 7 goes over 5, 25, 26, 31, 23, 16, 14. And 14 × 14 = 196, the remainder is 31. 31 × 14 = 434, and the remainder is 5. If the signature is changed by only 1, something completely different comes out.
:::
:::

::: exercise 2 Faster powers
`power` in `toy.c` needs 2753 multiplications. For a real key with 600 digits, the universe would not live long enough. There is a trick: one goes through the exponent *bit by bit*. An example: 5 is `101` in binary, so a to the power of 5 is a⁴ × a¹. The numbers a¹, a², a⁴, a⁸ and so on are found by squaring again and again. One multiplies only those together for which the bit is 1.

Complete `power` in this way. `steps` counts the rounds of the loop. The program should print 493 and 12 steps, then 959366170 and 40 steps.

```c file=ex2-start.c std=gnu17 starter
#include <stdint.h>
#include <stdio.h>

static int steps;

/* base to the power of exponent, remainder when divided by n (n below 2^32) */
static uint64_t power(uint64_t base, uint64_t exponent, uint64_t n)
{
    uint64_t result = 1;

    /* TODO */
    (void)base;
    (void)exponent;
    (void)n;
    return result;
}

int main(void)
{
    printf("%llu\n", (unsigned long long)power(3208, 2753, 3233));
    printf("%d steps\n", steps);
    steps = 0;
    printf("%llu\n", (unsigned long long)power(2, 1000000000000, 1000000007));
    printf("%d steps\n", steps);
    return 0;
}
```

::: hint
While `exponent` is larger than 0: if the lowest bit is 1, `result = result * base % n`. Then `base = base * base % n`, and move `exponent` to the right by 1.
:::

::: solution
```c file=ex2.c std=gnu17
#include <stdint.h>
#include <stdio.h>

static int steps;

/* base to the power of exponent, remainder when divided by n (n below 2^32) */
static uint64_t power(uint64_t base, uint64_t exponent, uint64_t n)
{
    uint64_t result = 1;

    for (base %= n; exponent > 0; exponent >>= 1) {
        if (exponent & 1) {
            result = result * base % n;
        }
        base = base * base % n;
        steps++;
    }
    return result;
}

int main(void)
{
    printf("%llu\n", (unsigned long long)power(3208, 2753, 3233));
    printf("%d steps\n", steps);
    steps = 0;
    printf("%llu\n", (unsigned long long)power(2, 1000000000000, 1000000007));
    printf("%d steps\n", steps);
    return 0;
}
```

```output for=ex2.c
493
12 steps
959366170
40 steps
```

12 steps in place of 2753, and 40 in place of a million millions. The number of steps is the number of bits of the exponent. For a key with 2048 bits, these are about 2000 steps, only with very long numbers.
:::
:::

::: exercise 3 A comparison with a hole
This function compares two hashes. It accepts a wrong one, and this has really happened: a company used a function for *strings* to compare hashes. Correct `same_hash`, so that all 8 bytes are always compared.

```c file=ex3-start.c std=gnu17 starter
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { SIZE = 8 };

static bool same_hash(const unsigned char a[SIZE], const unsigned char b[SIZE])
{
    return strncmp((const char *)a, (const char *)b, SIZE) == 0;
}

int main(void)
{
    const unsigned char right[SIZE] = {0x3a, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};
    const unsigned char forged[SIZE] = {0x3a, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    const unsigned char other[SIZE] = {0x3b, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};

    printf("right: %s\n", same_hash(right, right) ? "same" : "different");
    printf("forged: %s\n", same_hash(right, forged) ? "same" : "different");
    printf("other: %s\n", same_hash(right, other) ? "same" : "different");
    return 0;
}
```

::: hint
What does the byte `0x00` mean for a function that compares strings?
:::

::: hint
Collect all differences in one variable: `different |= a[i] ^ b[i]`. The loop then always goes through all bytes, and so it always takes the same time.
:::

::: solution
```c file=ex3.c std=gnu17
#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 8 };

static bool same_hash(const unsigned char a[SIZE], const unsigned char b[SIZE])
{
    unsigned char different = 0;

    for (int i = 0; i < SIZE; i++) {
        different |= a[i] ^ b[i];
    }
    return different == 0;
}

int main(void)
{
    const unsigned char right[SIZE] = {0x3a, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};
    const unsigned char forged[SIZE] = {0x3a, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    const unsigned char other[SIZE] = {0x3b, 0x00, 0x91, 0x44, 0xc2, 0x18, 0x77, 0x05};

    printf("right: %s\n", same_hash(right, right) ? "same" : "different");
    printf("forged: %s\n", same_hash(right, forged) ? "same" : "different");
    printf("other: %s\n", same_hash(right, other) ? "same" : "different");
    return 0;
}
```

```output for=ex3.c
right: same
forged: different
other: different
```

`strncmp` stops at the first 0. So only two bytes had to be right. An attacker tries out some 65,000 variants, and one of them fits. This is the story of the Wii from [Copying and comparing strings](05-06-strings-by-hand.md). `memcmp` would be right here as well. But it stops at the first difference, and with secret values, the time that it needs can give something away. The loop with `|=` avoids both.
:::
:::

::: exercise 4 Genuine or forged?
Write `ex4.c`. `./ex4 N KEY` gets the public key, and reads signed messages from standard input: `SIGNATURE TEXT`. The hash is a very simple one: begin with 7, and for each character of the text, `hash = (hash * 31 + character) % N`. A message is genuine if the signature to the power of KEY gives this hash (always with the remainder of N). For `./ex4 3233 17` and

```text
2109 open the door
2109 open the window
811 version 5
```

it prints

```text
genuine: open the door
FORGED: open the window
genuine: version 5
```

The text begins behind the first blank, and goes to the end of the line. It may be empty. N is from 2 to 1,000,000,000, KEY from 1 to 1,000,000,000, the signature from 0 to N − 1. A line has at most 200 characters. The exit status is 0 if all are genuine, otherwise 1. A line that does not begin with a number in this range, or that has no blank behind it: `line N: wrong` on stderr and exit status 2. Wrong use: `Usage: ex4 N KEY` on stderr and 2.

::: hint
Take the fast `power` from exercise 2. With `uint64_t`, nothing overflows here.
:::

::: hint
`strtoul` tells you with `end` where the number ends. There must be a blank, and the text begins behind it.
:::

::: solution
```c file=ex4.c std=gnu17 args="3233 17" input="2109 open the door\n2109 open the window\n811 version 5\n" exit=1
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t power(uint64_t base, uint64_t exponent, uint64_t n)
{
    uint64_t result = 1 % n;

    for (base %= n; exponent > 0; exponent >>= 1) {
        if (exponent & 1) {
            result = result * base % n;
        }
        base = base * base % n;
    }
    return result;
}

static uint64_t hash_of(const char *text, uint64_t n)
{
    uint64_t hash = 7 % n;

    for (; *text != '\0'; text++) {
        hash = (hash * 31 + (unsigned char)*text) % n;
    }
    return hash;
}

/* A number at the beginning of the text, up to most. end: behind it. */
static bool parse(const char *text, unsigned long long most, uint64_t *value, char **end)
{
    unsigned long long n = strtoull(text, end, 10);

    *value = n;
    return isdigit((unsigned char)text[0]) && n <= most;
}

int main(int argc, char *argv[])
{
    char line[220];
    char *end = NULL;
    uint64_t n = 0;
    uint64_t key = 0;
    bool all = true;

    if (argc != 3 || !parse(argv[1], 1000000000, &n, &end) || *end != '\0' || n < 2
        || !parse(argv[2], 1000000000, &key, &end) || *end != '\0' || key < 1) {
        fprintf(stderr, "Usage: ex4 N KEY\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        uint64_t signature = 0;

        line[strcspn(line, "\n")] = '\0';
        if (!parse(line, n - 1, &signature, &end) || *end != ' ') {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const char *text = end + 1;
        bool genuine = power(signature, key, n) == hash_of(text, n);

        printf("%s: %s\n", genuine ? "genuine" : "FORGED", text);
        all = all && genuine;
    }
    return all ? 0 : 1;
}
```

```output for=ex4.c stream=stdout
genuine: open the door
FORGED: open the window
genuine: version 5
```

```output for=ex4.c stream=stdout args="3233 17" input="2109 open the door\n" exit=0
genuine: open the door
```


```output for=ex4.c args="3233 17" input="3233 too large\n" exit=2
3233 too large
line 1: wrong
```

```output for=ex4.c args="3233" input="" exit=2
Usage: ex4 N KEY
```

This simple hash is not a cryptographic one. There are only 3233 different values, so an attacker who is allowed to add some characters to the text finds one with the same hash within a moment. A signature is only as good as its hash.
:::
:::

::: challenge 5 Break the small key
In RSA, the private key can be calculated from the public one, if one can find the two prime numbers P and Q whose product is N. Then:

- PHI = (P − 1) × (Q − 1)
- the private key D is the smallest number from 1 on for which KEY × D, divided by PHI, leaves the remainder 1.

Write `ex5.c`. `./ex5 N KEY` prints the primes, the smaller one first, and the private key. For `./ex5 3233 17`:

```text
3233 = 53 x 61
private key 2753
```

N is from 6 to 1,000,000,000,000, KEY from 2 to 1,000,000. If N is not the product of two different primes, print `not a key` and end with exit status 1. The same if there is no such D, or if KEY is not smaller than PHI. Wrong use: `Usage: ex5 N KEY` on stderr and 2. Your program should not need more than a second.

::: hint
Look for the smallest divisor from 2 on. It is always a prime number. It is at most the square root of N, so at most a million. Then check whether the other factor is a prime number, too.
:::

::: hint
To find D, do not try out all numbers. "KEY × D divided by PHI leaves the remainder 1" means: KEY × D = 1 + i × PHI, for some whole number `i`. So go through `i` = 0, 1, 2, ... until `1 + i * PHI` can be divided by KEY without a remainder. (Since D is smaller than PHI, `i` is always smaller than KEY.)
:::

::: solution
```c file=ex5.c std=gnu17 args="3233 17"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* The smallest divisor from 2 on. For a prime number, this is n itself. */
static long long smallest_divisor(long long n)
{
    for (long long i = 2; i * i <= n; i++) {
        if (n % i == 0) {
            return i;
        }
    }
    return n;
}

static bool parse(const char *text, long long least, long long most, long long *value)
{
    char *end = NULL;

    *value = strtoll(text, &end, 10);
    return isdigit((unsigned char)text[0]) && *end == '\0' && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    long long n = 0;
    long long key = 0;

    if (argc != 3 || !parse(argv[1], 6, 1000000000000, &n) || !parse(argv[2], 2, 1000000, &key)) {
        fprintf(stderr, "Usage: ex5 N KEY\n");
        return 2;
    }

    long long p = smallest_divisor(n);
    long long q = n / p;
    long long phi = (p - 1) * (q - 1);

    if (p == n || p == q || smallest_divisor(q) != q || key >= phi) {
        printf("not a key\n");
        return 1;
    }
    for (long long i = 0; i < key; i++) {
        if ((1 + i * phi) % key == 0) {
            printf("%lld = %lld x %lld\n", n, p, q);
            printf("private key %lld\n", (1 + i * phi) / key);
            return 0;
        }
    }
    printf("not a key\n");
    return 1;
}
```

```output for=ex5.c
3233 = 53 x 61
private key 2753
```

```output for=ex5.c args="999962000357 65537" exit=0
999962000357 = 999979 x 999983
private key 839354861861
```

```output for=ex5.c args="3233 6" exit=1
not a key
```

```output for=ex5.c args="49 5" exit=1
not a key
```

```output for=ex5.c args="3233" exit=2
Usage: ex5 N KEY
```

A key with 12 digits falls within milliseconds. With each two more digits, it takes about ten times as long. With 600 digits, nobody knows a way. The whole safety of RSA is based on this: multiplying is easy, taking apart is hard. Nobody has *proved* that there is no fast way.
:::
:::

## Quiz [Core]

```quiz
Q: What does a right CRC say about an image?
- [ ] It comes from the maker. :: Everybody can calculate a CRC.
- [x] It was probably not changed by accident. :: Yes. Against people who do it on purpose, it does not help.
- [ ] It contains no mistakes in the program. :: No checksum can say this.
why: A CRC is against noise, a signature is against people.

Q: Which key is in the devices?
- [x] the public one :: Yes. With it, one can only check.
- [ ] the private one :: Then opening a single device would be enough to sign for all.
- [ ] both :: The private one never leaves the maker.
why: Everybody can check, only one can sign.

Q: An attacker installs an old version with a known hole. Its signature is right. What was missing?
- [ ] a longer key :: The signature was not broken.
- [ ] encryption :: The attacker need not read the program for this.
- [x] a smallest allowed version :: Yes, a protection against going back.
why: A signature never expires.

Q: What is the root of trust?
- [ ] the server with the updates :: The device must not trust it. The signature is enough.
- [x] the first program, which cannot be changed, together with its key :: Yes. It checks the next step, and so on.
- [ ] the application :: It is at the end of the chain.
why: If the first link can be replaced, all others are worthless.

Q: Why was the private key of the PlayStation 3 found?
- [ ] Somebody stole it from the company. :: It was calculated.
- [ ] The method ECDSA is broken. :: It is safe if one uses it rightly.
- [x] The same "random" number was used for every signature. :: Yes. Two equations were enough.
why: In cryptography, small mistakes in the use are the usual way in.
```

::: summary
- CRC: against accidents. Signature: against people.
- A cryptographic hash is a fingerprint. SHA-256 has 32 bytes.
- The private key signs, at the maker. The public key checks, in each device.
- Sign everything that the device uses, also version and product.
- Secure boot: each step checks the next one. The first one cannot be changed.
- Rollback protection: a smallest allowed version.
- Do not write cryptography yourself. Test with wrong signatures.

| You want | Take |
|---|---|
| to notice errors on the way | CRC |
| to compare whether two files are equal | SHA-256 |
| to know that it comes from the maker | signature, such as Ed25519 |
| to have the same with a common secret | HMAC |
| that nobody can read it | encryption, in addition |
:::

The device is now protected, also against you: with the read-out protection, no debug probe gets in any more. But during development, you need this door. What exactly is behind the small connector with ten pins, and what can one do with it if printing texts is not enough? This is the next chapter.
