#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "crc16.h"

enum { START = 0x7E, BODY = 5, SENSORS = 8 };

struct receiver {
    enum { WAITING, COLLECTING } state;
    uint8_t body[BODY];
    int count;
    int good;
    int damaged;
    int skipped;
};

static void finish(struct receiver *r)
{
    /* over the content and its CRC together, the result is 0 */
    if (r->count < BODY || crc16(CRC16_START, r->body, BODY) != 0 || r->body[0] < 1
        || r->body[0] > SENSORS) {
        printf("damaged\n");
        r->damaged++;
    } else {
        int raw = (int16_t)(r->body[1] << 8 | r->body[2]);
        int hundredths = (raw * 100 + (raw >= 0 ? 128 : -128)) / 256;
        int positive = hundredths < 0 ? -hundredths : hundredths;

        printf("sensor %d: %s%d.%02d\n", r->body[0], hundredths < 0 ? "-" : "", positive / 100,
               positive % 100);
        r->good++;
    }
    r->state = WAITING;
}

static void receive(struct receiver *r, uint8_t byte)
{
    switch (r->state) {
    case WAITING:
        if (byte == START) {
            r->state = COLLECTING;
            r->count = 0;
        } else {
            r->skipped++;
        }
        break;
    case COLLECTING:
        r->body[r->count] = byte;
        r->count++;
        if (r->count == BODY) {
            finish(r);
        }
        break;
    }
}

int main(void)
{
    struct receiver r = {0};
    char word[4] = "";

    while (scanf("%3s", word) == 1) {
        unsigned int byte = 0;

        if (strlen(word) != 2 || !isxdigit((unsigned char)word[0])
            || !isxdigit((unsigned char)word[1]) || sscanf(word, "%x", &byte) != 1) {
            fprintf(stderr, "wrong input\n");
            return 2;
        }
        receive(&r, (uint8_t)byte);
    }
    if (r.state == COLLECTING) {
        finish(&r);
    }
    printf("%d good, %d damaged, %d skipped\n", r.good, r.damaged, r.skipped);
    return 0;
}
