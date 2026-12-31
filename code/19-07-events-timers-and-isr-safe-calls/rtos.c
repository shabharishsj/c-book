#include <string.h>

#include "FreeRTOS.h"
#include "say.h"

void rtos_failed(const char *file, int line)
{
    const char *slash = strrchr(file, '/');     /* only the name, without the folders */

    say("FreeRTOS complains: ");
    say(slash == NULL ? file : slash + 1);
    say_number(" line", (uint32_t)line);
    stop();
}
