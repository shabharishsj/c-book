#include "FreeRTOS.h"
#include "say.h"

void rtos_failed(const char *file, int line)
{
    say("FreeRTOS complains: ");
    say(file);
    say_number(" line", (uint32_t)line);
    stop();
}
