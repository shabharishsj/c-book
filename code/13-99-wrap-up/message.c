#include "message.h"

#include <string.h>
#include "bits.h"

enum { START = 0xA5, HEAD = 2, TAIL = 1, PRINTABLE_FIRST = 32, PRINTABLE_LAST = 126 };

/* CRC-8 with the polynomial 0x07. */
static uint8_t crc8(const uint8_t *bytes, size_t size)
{
    uint8_t crc = 0;

    for (size_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; bit++) {
            unsigned int shifted = (unsigned int)crc << 1;

            crc = (uint8_t)((crc & 0x80U) != 0 ? shifted ^ 0x07U : shifted);
        }
    }
    return crc;
}

static bool is_printable(int c)
{
    return c >= PRINTABLE_FIRST && c <= PRINTABLE_LAST;
}

/* Fails for a negative value as well: as uint32_t, it is far too large. */
static void put(struct bit_writer *w, int value, int width)
{
    bits_put(w, (uint32_t)value, width);
}

static void put_text(struct bit_writer *w, const char *text)
{
    size_t length = strlen(text);

    if (length < 1 || length > TEXT_MAX) {
        w->failed = true;
        return;
    }
    put(w, (int)length, 5);
    for (size_t i = 0; i < length; i++) {
        if (!is_printable((unsigned char)text[i])) {
            w->failed = true;
        }
        put(w, (unsigned char)text[i] & 0x7F, 7);
    }
}

size_t message_encode(const struct message *m, uint8_t *frame, size_t size)
{
    uint8_t payload[PAYLOAD_MAX] = {0};
    struct bit_writer w = bits_write_to(payload, sizeof payload);

    put(&w, (int)m->kind, 4);
    put(&w, m->sensor, 6);
    put(&w, m->number, 6);
    switch (m->kind) {
    case MESSAGE_TEMPERATURE:
        bits_put_signed(&w, m->as.temperature.tenths, 12);
        put(&w, m->as.temperature.battery, 4);
        break;
    case MESSAGE_DOOR:
        put(&w, m->as.door.open, 1);
        put(&w, m->as.door.count, 10);
        break;
    case MESSAGE_TEXT:
        put_text(&w, m->as.text);
        break;
    default:
        return 0;
    }

    size_t length = bits_bytes_used(&w);

    if (w.failed || size < HEAD + length + TAIL) {
        return 0;
    }
    frame[0] = START;
    frame[1] = (uint8_t)length;
    memcpy(frame + HEAD, payload, length);
    frame[HEAD + length] = crc8(frame + 1, 1 + length);
    return HEAD + length + TAIL;
}

static void get_text(struct bit_reader *r, char *text)
{
    uint32_t length = bits_get(r, 5);

    if (length < 1) {
        r->failed = true;
    }
    for (uint32_t i = 0; i < length; i++) {
        uint32_t c = bits_get(r, 7);

        if (!is_printable((int)c)) {
            r->failed = true;
            return;
        }
        text[i] = (char)c;
    }
    text[length] = '\0';
}

enum decode_result message_decode(struct message *m, const uint8_t *frame, size_t size)
{
    struct message result = {.kind = MESSAGE_TEMPERATURE};

    if (size < HEAD + 1 + TAIL) {
        return DECODE_SHORT;
    }
    if (frame[0] != START) {
        return DECODE_START;
    }

    size_t length = frame[1];

    if (length < 1 || length > PAYLOAD_MAX || size != HEAD + length + TAIL) {
        return DECODE_LENGTH;
    }
    if (frame[HEAD + length] != crc8(frame + 1, 1 + length)) {
        return DECODE_DAMAGED;
    }

    struct bit_reader r = bits_read_from(frame + HEAD, length);
    uint32_t kind = bits_get(&r, 4);

    result.sensor = (int)bits_get(&r, 6);
    result.number = (int)bits_get(&r, 6);
    switch (kind) {
    case MESSAGE_TEMPERATURE:
        result.as.temperature.tenths = bits_get_signed(&r, 12);
        result.as.temperature.battery = (int)bits_get(&r, 4);
        break;
    case MESSAGE_DOOR:
        result.as.door.open = bits_get(&r, 1) != 0;
        result.as.door.count = (int)bits_get(&r, 10);
        break;
    case MESSAGE_TEXT:
        get_text(&r, result.as.text);
        break;
    default:
        return DECODE_CONTENT;
    }
    result.kind = (enum message_kind)kind;

    /* Only filling bits may be left: fewer than 8, and all of them 0. */
    size_t rest = bits_left(&r);

    if (r.failed || rest >= 8 || (rest > 0 && bits_get(&r, (int)rest) != 0)) {
        return DECODE_CONTENT;
    }
    *m = result;
    return DECODE_OK;
}
