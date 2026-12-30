#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

static bool starts_name(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static bool is_name(const char *text)
{
    if (!starts_name(text[0])) {
        return false;                       /* also for the empty text */
    }
    for (int i = 1; text[i] != '\0'; i++) {
        if (!starts_name(text[i]) && !isdigit((unsigned char)text[i])) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    const char *const samples[] = {"room_2", "2nd_room", "_", "", "a-b"};

    for (int i = 0; i < 5; i++) {
        printf("%-10s %s\n", samples[i], is_name(samples[i]) ? "yes" : "no");
    }
    return 0;
}
