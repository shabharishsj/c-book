#include "FreeRTOS.h"
#include "event_groups.h"
#include "say.h"
#include "task.h"

enum { SENSOR_READY = 1u << 0, CARD_READY = 1u << 1, RADIO_READY = 1u << 2 };

static EventGroupHandle_t started;

struct part {
    const char *name;
    uint32_t bit;
    uint32_t time;                              /* so long it takes to start, ms */
};

static const struct part parts[] = {
    {"sensor", SENSOR_READY, 20}, {"card", CARD_READY, 150}, {"radio", RADIO_READY, 80}
};

static void run_part(void *context)
{
    const struct part *part = context;

    vTaskDelay(pdMS_TO_TICKS(part->time));      /* plays the starting */
    say(part->name);
    say_number(" is ready at", xTaskGetTickCount());
    xEventGroupSetBits(started, part->bit);
    vTaskDelay(portMAX_DELAY);
}

static void run_control(void *context)
{
    const EventBits_t all = SENSOR_READY | CARD_READY | RADIO_READY;
    EventBits_t bits = 0;

    (void)context;
    /* Leave the bits set afterwards (pdFALSE), and wait for all (pdTRUE). */
    bits = xEventGroupWaitBits(started, all, pdFALSE, pdTRUE, pdMS_TO_TICKS(LIMIT));
    if ((bits & all) == all) {
        say_number("control: begins at", xTaskGetTickCount());
    } else {
        say_hex("control: gives up, bits", bits);
    }
    stop();
}

int main(void)
{
    BaseType_t ok = pdPASS;

    started = xEventGroupCreate();
    if (started == NULL || xTaskCreate(run_control, "control", 128, NULL, 3, NULL) != pdPASS) {
        ok = pdFAIL;
    }
    for (int i = 0; i < 3 && ok == pdPASS; i++) {
        ok = xTaskCreate(run_part, parts[i].name, 128, (void *)&parts[i], 1, NULL);
    }
    if (ok != pdPASS) {
        say("not enough memory\n");
        return 1;
    }
    vTaskStartScheduler();
    return 1;
}
