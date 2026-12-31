/* The device: each part of the program is a task. */
#include "FreeRTOS.h"
#include "event_groups.h"
#include "task.h"

#include "board.h"
#include "chip.h"
#include "control.h"
#include "keeper.h"
#include "post-rtos.h"
#include "saver.h"
#include "talk.h"

enum { TOO_MANY = 3, PATIENCE_MS = 200 };

/* Each task reports with its bit that it is alive. */
enum { CONTROL_ALIVE = 1u << 0, TALK_ALIVE = 1u << 1, SAVER_ALIVE = 1u << 2 };
enum { ALL_ALIVE = CONTROL_ALIVE | TALK_ALIVE | SAVER_ALIVE };

static EventGroupHandle_t alive;
static struct control control;
static struct talk talk;

static void run_control(void *context)
{
    TickType_t due = xTaskGetTickCount();

    (void)context;
    for (;;) {
        xTaskDelayUntil(&due, 1);
        control_step(&control, board_ms());
        control_answer(&control, board_ms());
        xEventGroupSetBits(alive, CONTROL_ALIVE);
    }
}

static void run_talk(void *context)
{
    (void)context;
    for (;;) {
        talk_round(&talk, PATIENCE_MS);
        xEventGroupSetBits(alive, TALK_ALIVE);
    }
}

static void run_saver(void *context)
{
    (void)context;
    for (;;) {
        saver_round(PATIENCE_MS);
        xEventGroupSetBits(alive, SAVER_ALIVE);
    }
}

/* The only one that feeds the watchdog, and only if all others have reported. */
static void run_supervisor(void *context)
{
    bool forgotten = false;

    (void)context;
    for (;;) {
        EventBits_t bits = xEventGroupWaitBits(alive, ALL_ALIVE, pdTRUE, pdTRUE, portMAX_DELAY);

        if ((bits & ALL_ALIVE) == ALL_ALIVE) {
            board_feed();
        }
        if (!forgotten && board_ms() >= 2 * MINUTE_MS) {
            forgotten = true;
            board_running_well();
        }
        vTaskDelay(pdMS_TO_TICKS(PATIENCE_MS));
    }
}

static const struct {
    const char *name;
    TaskFunction_t run;
    configSTACK_DEPTH_TYPE words;
    UBaseType_t priority;
} plan[] = {
    {"supervisor", run_supervisor, 112, 4},
    {"control", run_control, 256, 3},
    {"talk", run_talk, 256, 2},
    {"saver", run_saver, 256, 1}
};

enum { TASKS = sizeof plan / sizeof plan[0] };

static TaskHandle_t handles[TASKS];

bool board_task(int i, const char **name, unsigned int *words_left)
{
    if (i >= TASKS) {
        return false;
    }
    *name = plan[i].name;
    *words_left = (unsigned int)uxTaskGetStackHighWaterMark(handles[i]);
    return true;
}

int main(void)
{
    struct settings settings = {.target = START_TARGET, .mode = MODE_AUTO};
    bool ok = post_start();
    struct board_past past = board_start();
    bool safe_mode = past.in_a_row >= TOO_MANY;
    bool found = keeper_load(&settings);

    alive = xEventGroupCreate();
    ok = ok && alive != NULL;
    talk_start(&talk, past, found ? &settings : NULL, safe_mode);
    control_start(&control, settings, safe_mode, 0);
    for (int i = 0; i < TASKS; i++) {
        ok = ok && xTaskCreate(plan[i].run, plan[i].name, plan[i].words, NULL, plan[i].priority,
                               &handles[i]) == pdPASS;
    }
    configASSERT(ok);
    vTaskStartScheduler();
    return 1;
}
