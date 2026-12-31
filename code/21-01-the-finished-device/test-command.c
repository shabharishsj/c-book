#include "check.h"
#include "command.h"

/* Types a text. Returns the last complete line, or "(none)". */
static const char *type(struct line *l, const char *text)
{
    static char last[LINE_LENGTH + 1];

    strcpy(last, "(none)");
    for (; *text != '\0'; text++) {
        if (line_add(l, *text)) {
            strcpy(last, l->text);
        }
    }
    return last;
}

static void test_lines(void)
{
    struct line l = {0};

    CHECK_TEXT("(none)", type(&l, "sta"));
    CHECK_TEXT("status", type(&l, "tus\r"));
    CHECK_TEXT("", type(&l, "\n"));
    CHECK_TEXT("log", type(&l, "\b\bloh\bg\r"));
    CHECK_TEXT("ack", type(&l, "a\x01" "c\x1Bk\r"));
    CHECK_TEXT("123456789012345678901234567890", type(&l, "123456789012345678901234567890\r"));
    CHECK_TEXT("?", type(&l, "1234567890123456789012345678901\r"));
    CHECK_TEXT("status", type(&l, "status\r"));             /* and everything is fine again */
}

static void test_commands(void)
{
    static const struct {
        const char *text;
        enum command_kind kind;
        int value;
    } cases[] = {
        {"", COMMAND_NONE, 0}, {"status", COMMAND_STATUS, 0}, {"log", COMMAND_LOG, 0},
        {"ack", COMMAND_ACK, 0}, {"max 8", COMMAND_MAX, 80}, {"max 10.5", COMMAND_MAX, 105},
        {"max 0", COMMAND_MAX, 0}, {"max 99.9", COMMAND_MAX, 999},
        {"max", COMMAND_UNKNOWN, 0}, {"max ", COMMAND_UNKNOWN, 0}, {"max 100", COMMAND_UNKNOWN, 0},
        {"max -5", COMMAND_UNKNOWN, 0}, {"max 8.", COMMAND_UNKNOWN, 0},
        {"max 8.55", COMMAND_UNKNOWN, 0}, {"max 8x", COMMAND_UNKNOWN, 0},
        {"max  8", COMMAND_UNKNOWN, 0}, {"Status", COMMAND_UNKNOWN, 0},
        {"status ", COMMAND_UNKNOWN, 0}, {"?", COMMAND_UNKNOWN, 0},
        {"max 99999999999999999999", COMMAND_UNKNOWN, 0},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        struct command c = command_parse(cases[i].text);

        CHECK_INT(cases[i].kind, c.kind);
        CHECK_INT(cases[i].value, c.value);
    }
}

int main(void)
{
    test_lines();
    test_commands();
    return check_result("command");
}
