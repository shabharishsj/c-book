#include <stdio.h>

enum style {
    STYLE_BOLD      = 1u << 0,
    STYLE_ITALIC    = 1u << 1,
    STYLE_UNDERLINE = 1u << 2,
    STYLE_STRIKE    = 1u << 3
};

static void show(const char *step, unsigned int style)
{
    printf("%-8s %2u  %s%s%s%s\n", step, style,
           style & STYLE_BOLD ? "bold " : "",
           style & STYLE_ITALIC ? "italic " : "",
           style & STYLE_UNDERLINE ? "underline " : "",
           style & STYLE_STRIKE ? "strike " : "");
}

int main(void)
{
    unsigned int style = STYLE_BOLD | STYLE_UNDERLINE;

    show("start", style);
    style |= STYLE_ITALIC;
    show("set", style);
    style &= ~(unsigned int)STYLE_BOLD;
    show("clear", style);
    style ^= STYLE_STRIKE;
    show("toggle", style);
    style ^= STYLE_STRIKE;
    show("toggle", style);
    return 0;
}
