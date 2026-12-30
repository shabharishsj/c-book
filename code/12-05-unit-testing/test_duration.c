#include "check.h"
#include "duration.h"

/* Every good text, with its minutes. */
static void test_good(void)
{
    static const struct {
        const char *text;
        int minutes;
    } cases[] = {
        {"0", 0}, {"45", 45}, {"90", 90}, {"1440", 1440},
        {"0:00", 0}, {"0:05", 5}, {"1:30", 90}, {"1:59", 119},
        {"01:30", 90}, {"24:00", 1440},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int minutes = -1;

        bool accepted = duration_parse(cases[i].text, &minutes);

        if (!accepted || minutes != cases[i].minutes) {
            printf("problem with \"%s\":\n", cases[i].text);
        }
        CHECK(accepted);
        CHECK_INT(cases[i].minutes, minutes);
    }
}

/* Every bad text must be refused, and must not touch the result. */
static void test_bad(void)
{
    static const char *const cases[] = {
        "", ":", ":30", "1:", "1:5", "1:60", "1:300", "24:01", "1441",
        "-5", " 5", "5 ", "1:30x", "1:3a", "1:30:00", "hello",
        "99999999999:00", "0:0000000030",
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        int minutes = 7;

        bool accepted = duration_parse(cases[i], &minutes);

        if (accepted || minutes != 7) {
            printf("problem with \"%s\":\n", cases[i]);
        }
        CHECK(!accepted);
        CHECK_INT(7, minutes);
    }
}

int main(void)
{
    test_good();
    test_bad();
    return check_result("duration");
}
