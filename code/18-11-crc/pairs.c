#include <stdio.h>
#include "crc16.h"

enum { SIZE = 16, BITS = SIZE * 8 };

static uint8_t sum(const uint8_t *data)
{
    unsigned int total = 0;

    for (int i = 0; i < SIZE; i++) {
        total += data[i];
    }
    return (uint8_t)total;
}

static void flip(uint8_t *data, int bit)
{
    data[bit / 8] ^= (uint8_t)(1u << bit % 8);
}

int main(void)
{
    uint8_t data[SIZE + 1] = "temperature 21.5";
    const uint16_t right_crc = crc16(CRC16_START, data, SIZE);
    const uint8_t right_sum = sum(data);
    int pairs = 0;
    int sum_blind = 0;
    int crc_blind = 0;

    for (int a = 0; a < BITS; a++) {
        for (int b = a + 1; b < BITS; b++) {
            flip(data, a);
            flip(data, b);
            pairs++;
            sum_blind += sum(data) == right_sum;
            crc_blind += crc16(CRC16_START, data, SIZE) == right_crc;
            flip(data, a);
            flip(data, b);
        }
    }
    printf("%d pairs, not noticed: sum %d, CRC %d\n", pairs, sum_blind, crc_blind);
    return 0;
}
