#include "board.h"

enum { DOT_MS = 100, DASH_MS = 300, GAP_MS = 100, LETTER_MS = 200, TEXT_MS = 400 };

static const char *const codes[26] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..",
    "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-",
    "-.--", "--.."
};

static void send_letter(const char *code)
{
    for (; *code != '\0'; code++) {
        LEDS |= LED0;
        wait_ms(*code == '.' ? DOT_MS : DASH_MS);
        LEDS &= ~LED0;
        wait_ms(GAP_MS);
    }
    wait_ms(LETTER_MS);
}

static void send(const char *text)
{
    for (; *text != '\0'; text++) {
        if (*text >= 'A' && *text <= 'Z') {
            send_letter(codes[*text - 'A']);
        }
    }
    wait_ms(TEXT_MS);
}

int main(void)
{
    for (;;) {
        send("ET");
    }
}
