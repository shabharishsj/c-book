#include "board-mock.h"

#include <assert.h>
#include <string.h>

struct board_mock board;

void board_reset(void)
{
    board = (struct board_mock){.room = 180};
    memset(board.memory, 0xFF, sizeof board.memory);
}

void board_fail(int call, bool stays_broken)
{
    board.memory_calls = 0;
    board.memory_fails_at = call;
    board.memory_stays_broken = stays_broken;
}

static bool memory_works(void)
{
    board.memory_calls++;
    if (board.memory_fails_at == 0 || board.memory_calls < board.memory_fails_at) {
        return true;
    }
    return board.memory_calls > board.memory_fails_at && !board.memory_stays_broken;
}

bool board_memory_read(unsigned int place, void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE);
    if (!memory_works()) {
        return false;
    }
    memcpy(data, board.memory + place, size);
    return true;
}

bool board_memory_write(unsigned int place, const void *data, size_t size)
{
    assert(place + size <= MEMORY_SIZE && place % MEMORY_PAGE + size <= MEMORY_PAGE);
    if (!memory_works()) {
        return false;
    }
    memcpy(board.memory + place, data, size);
    board.memory_writes++;
    return true;
}

void board_burner(bool fan, bool valve, bool spark)
{
    assert(fan || !valve);                      /* never gas without the fan */
    assert(valve || !spark);
    board.fan = fan;
    board.valve = valve;
}

bool board_flame(void)
{
    return board.valve && !board.is_gas_off;
}

bool board_button(enum board_button which)
{
    (void)which;
    return false;
}

bool board_temperature(int *tenths)
{
    if (board.is_thermometer_broken) {
        return false;
    }
    *tenths = board.room;
    return true;
}

void board_restart(void)
{
    board.restarts++;
}
