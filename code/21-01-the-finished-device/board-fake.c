#include "board-fake.h"

#include <assert.h>
#include <string.h>

struct fake fake;

void fake_reset(void)
{
    fake = (struct fake){.tenths = 50, .typed = ""};
    memset(fake.memory, 0xFF, sizeof fake.memory);
}

bool board_start(void)
{
    return false;
}

uint32_t board_ms(void)
{
    return fake.ms;
}

void board_sleep(void)
{
    fake.ms++;
}

void board_feed(void)
{
}

bool board_temperature(int *tenths)
{
    if (!fake.is_thermometer_broken) {
        *tenths = fake.tenths;
    }
    return !fake.is_thermometer_broken;
}

void board_outputs(bool siren, bool lamp)
{
    fake.siren = siren;
    fake.lamp = lamp;
}

bool board_read(char *c)
{
    if (*fake.typed == '\0') {
        return false;
    }
    *c = *fake.typed;
    fake.typed++;
    return true;
}

void board_write(char c)
{
    size_t length = strlen(fake.printed);

    assert(length + 1 < sizeof fake.printed);
    fake.printed[length] = c;
    fake.printed[length + 1] = '\0';
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE);
    fake.memory_calls++;
    if (fake.memory_calls == fake.memory_fails_at) {
        return false;
    }
    memcpy(data, fake.memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE && place % MEMORY_PAGE + size <= MEMORY_PAGE);
    fake.memory_calls++;
    if (fake.memory_calls == fake.memory_fails_at) {
        return false;
    }
    if (fake.writes_only > 0 && size > (size_t)fake.writes_only) {
        size = (size_t)fake.writes_only;
    }
    memcpy(fake.memory + place, data, size);
    return true;
}
