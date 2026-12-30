#include <stdio.h>

#define VALVE_ERRORS(X)                          \
    X(VALVE_OK, "no error")                      \
    X(VALVE_STUCK, "the valve does not move")    \
    X(VALVE_NO_POWER, "no voltage at the motor")

#define AS_ENUM(name, text) name,
#define AS_TEXT(name, text) [name] = text,

enum valve_error { VALVE_ERRORS(AS_ENUM) VALVE_ERROR_COUNT };

const char *valve_error_text(enum valve_error error)
{
    static const char *const texts[] = { VALVE_ERRORS(AS_TEXT) };

    if ((unsigned int)error >= VALVE_ERROR_COUNT) {
        return "unknown error";
    }
    return texts[error];
}

int main(void)
{
    printf("%s\n", valve_error_text(VALVE_STUCK));
    printf("%s\n", valve_error_text((enum valve_error)99));
    return 0;
}
