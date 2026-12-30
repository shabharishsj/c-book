#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bits.h"
#include "message.h"

static uint32_t next_random(void)
{
    static uint32_t state = 2463534242U;

    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

/* 1. The packer alone, at its limits. */
static void test_bits(void)
{
    uint8_t bytes[8] = {0};
    struct bit_writer w = bits_write_to(bytes, sizeof bytes);

    bits_put(&w, 5, 3);
    bits_put_signed(&w, -1, 5);
    bits_put(&w, UINT32_MAX, 32);
    bits_put_signed(&w, INT32_MIN, 24);
    assert(w.failed);                   /* does not fit into 24 bits */
    assert(bytes[0] == 0xBF && bytes[4] == 0xFF);

    struct bit_reader r = bits_read_from(bytes, 5);

    assert(bits_get(&r, 3) == 5);
    assert(bits_get_signed(&r, 5) == -1);
    assert(bits_get(&r, 32) == UINT32_MAX && !r.failed);
    assert(bits_get(&r, 1) == 0 && r.failed);

    w = bits_write_to(bytes, sizeof bytes);
    bits_put_signed(&w, INT32_MIN, 32);
    bits_put_signed(&w, INT32_MAX, 32);
    assert(!w.failed);
    r = bits_read_from(bytes, sizeof bytes);
    assert(bits_get_signed(&r, 32) == INT32_MIN);
    assert(bits_get_signed(&r, 32) == INT32_MAX);
}

/* 2. What goes in comes out again. */
static void test_there_and_back(void)
{
    uint8_t frame[FRAME_MAX];

    for (int tenths = -2048; tenths <= 2047; tenths++) {
        struct message in = {.kind = MESSAGE_TEMPERATURE, .sensor = 63, .number = 1,
                             .as.temperature = {.tenths = tenths, .battery = 15}};
        struct message out;
        size_t size = message_encode(&in, frame, sizeof frame);

        assert(size == 7);
        assert(message_decode(&out, frame, size) == DECODE_OK);
        assert(out.sensor == 63 && out.number == 1);
        assert(out.as.temperature.tenths == tenths && out.as.temperature.battery == 15);
    }

    struct message bad = {.kind = MESSAGE_TEMPERATURE, .as.temperature.tenths = 2048};

    assert(message_encode(&bad, frame, sizeof frame) == 0);
    bad.as.temperature.tenths = 0;
    bad.sensor = -1;
    assert(message_encode(&bad, frame, sizeof frame) == 0);
}

/* 3. Each single flipped bit is noticed. */
static void test_one_bit(void)
{
    struct message m = {.kind = MESSAGE_TEXT, .sensor = 7, .as.text = "pump 2 is running"};
    uint8_t frame[FRAME_MAX];
    size_t size = message_encode(&m, frame, sizeof frame);

    assert(size > 0);
    for (size_t i = 0; i < size * 8; i++) {
        frame[i / 8] ^= (uint8_t)(1U << i % 8);
        assert(message_decode(&m, frame, size) != DECODE_OK);
        frame[i / 8] ^= (uint8_t)(1U << i % 8);
    }
    assert(message_decode(&m, frame, size) == DECODE_OK);
}

/* 4. Rubbish. Whatever is accepted must give the same bytes again. */
static int test_rubbish(int rounds)
{
    int accepted = 0;

    for (int i = 0; i < rounds; i++) {
        uint8_t frame[FRAME_MAX];
        uint8_t again[FRAME_MAX];
        struct message m;
        size_t length = 1 + next_random() % 6;
        size_t size = length + 3;

        for (size_t k = 0; k < size; k++) {
            frame[k] = (uint8_t)next_random();
        }
        frame[0] = 0xA5;
        frame[1] = (uint8_t)length;
        frame[2] &= 0x3F;               /* a kind from 0 to 3 */
        if (message_decode(&m, frame, size) == DECODE_OK) {
            accepted++;
            assert(message_encode(&m, again, sizeof again) == size);
            assert(memcmp(frame, again, size) == 0);
        }
    }
    return accepted;
}

int main(void)
{
    test_bits();
    test_there_and_back();
    test_one_bit();
    printf("%d of 1000000 pieces of rubbish accepted\n", test_rubbish(1000000));
    printf("all tests passed\n");
    return 0;
}
