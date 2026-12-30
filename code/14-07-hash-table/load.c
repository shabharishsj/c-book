#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { KEYS = 10000, MOST_PLACES = 65536 };

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

int main(void)
{
    static int length[MOST_PLACES];

    for (uint32_t places = 64; places <= MOST_PLACES; places *= 4) {
        long steps = 0;
        int longest = 0;

        memset(length, 0, sizeof length);
        for (int i = 0; i < KEYS; i++) {
            char key[20] = "";

            snprintf(key, sizeof key, "customer%d", i);

            uint32_t place = hash_text(key) % places;

            length[place]++;
            /* it is hung in at the end of its list, so to find it later,
               one has to look at all entries up to it */
            steps += length[place];
            if (length[place] > longest) {
                longest = length[place];
            }
        }
        printf("%5u places, load %6.2f: %5.1f steps, longest list %d\n",
               (unsigned int)places, (double)KEYS / places, (double)steps / KEYS, longest);
    }
    return 0;
}
