#include <stdint.h>
#include <string.h>

#include "FreeRTOS.h"
#include "say.h"
#include "task.h"

static uint32_t checksum(const char *text)
{
    uint32_t sum = 0;

    for (; *text != '\0'; text++) {
        sum += (unsigned char)*text;
    }
    return sum;
}

__attribute__((noinline)) static void send(const char *text)
{
    char frame[80];

    strcpy(frame, "<");
    strcat(frame, text);
    strcat(frame, ">");
    say(frame);
    say_number(" sum", checksum(frame));
}

__attribute__((noinline)) static void report(uint32_t value)
{
    char text[40];

    strcpy(text, value > 200 ? "warm" : "cold");
    send(text);
}

static void run_report(void *context)
{
    (void)context;
    report(215);
    say_number("words never used", uxTaskGetStackHighWaterMark(NULL));
    stop();
}

int main(void)
{
    if (xTaskCreate(run_report, "report", 128, NULL, 1, NULL) != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
