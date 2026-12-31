#include "app.h"
#include "board-fake.h"
#include "check.h"

static struct app app;

static void begin(void)
{
    fake_reset();
    app_start(&app, false, fake.ms);
}

/* Lets time pass, and forgets what was printed before. */
static void seconds(int count)
{
    uint32_t end = fake.ms + (uint32_t)count * 1000;

    fake.printed[0] = '\0';
    while (fake.ms != end) {
        app_step(&app, fake.ms);
        fake.ms++;
    }
}

static const char *type(const char *text)
{
    fake.printed[0] = '\0';
    fake.typed = text;
    while (app_step(&app, fake.ms)) {
        /* until there is nothing to do */
    }
    return fake.printed;
}

static void test_start(void)
{
    begin();
    CHECK_TEXT("FRIDGE GUARD 1.0\n", fake.printed);
    CHECK_TEXT("now 5.0 (5.0 to 5.0), allowed 2.0 to 8.0, ok\n", type("status\r"));
}

static void test_alarm(void)
{
    begin();
    fake.tenths = 81;
    seconds(600);
    CHECK_TEXT("waiting\n", fake.printed);
    CHECK_INT(false, fake.siren || fake.lamp);
    seconds(2);
    CHECK_TEXT("ALARM\n", fake.printed);
    CHECK_INT(true, fake.siren && fake.lamp);
    CHECK_TEXT("quiet\n", type("ack\r"));
    CHECK_INT(true, !fake.siren && fake.lamp);
    fake.tenths = 80;                               /* just allowed */
    seconds(2);
    CHECK_TEXT("ok\n", fake.printed);
    CHECK_INT(false, fake.lamp);
}

/* In the night, nobody is there. In the morning, somebody must notice it. */
static void test_nobody_there(void)
{
    begin();
    fake.tenths = 19;                               /* too cold */
    seconds(700);
    CHECK_INT(true, fake.siren);
    fake.tenths = 50;
    seconds(3600);
    CHECK_TEXT("it was wrong\n", fake.printed);
    CHECK_INT(true, !fake.siren && fake.lamp);
    CHECK_TEXT("now 5.0 (1.9 to 5.0), allowed 2.0 to 8.0, it was wrong\n", type("status\r"));
    CHECK_TEXT("ok\n", type("ack\r"));
}

/* The door is open for nine minutes. */
static void test_no_false_alarm(void)
{
    begin();
    fake.tenths = 150;
    seconds(540);
    fake.tenths = 60;
    seconds(5000);
    CHECK_TEXT("ok\n", fake.printed);
    CHECK_INT(false, fake.siren || fake.lamp);
}

static void test_thermometer(void)
{
    begin();
    seconds(3);
    fake.is_thermometer_broken = true;
    seconds(2);
    CHECK_TEXT("", fake.printed);
    seconds(610);
    CHECK_TEXT("waiting\nALARM\n", fake.printed);
    CHECK_TEXT("- - - - - - - -\n", type("log\r"));
}

static void test_limit(void)
{
    begin();
    CHECK_TEXT("stored\n", type("max 10.5\r"));
    CHECK_TEXT("refused: only 4.0 to 12.0\n", type("max 12.1\r"));
    CHECK_TEXT("refused: only 4.0 to 12.0\n", type("max 0\r"));
    CHECK_TEXT("status, log, ack, max N\n", type("max\r"));
    fake.memory_calls = 0;
    fake.memory_fails_at = 1;
    CHECK_TEXT("not stored, please try again\n", type("max 7\r"));
    app_start(&app, true, fake.ms);                 /* a restart */
    CHECK_TEXT("not stored, please try again\nFRIDGE GUARD 1.0\nrestarted by the watchdog\n",
               fake.printed);
    CHECK_INT(105, app.upper);
}

int main(void)
{
    test_start();
    test_alarm();
    test_nobody_there();
    test_no_false_alarm();
    test_thermometer();
    test_limit();
    return check_result("app");
}
