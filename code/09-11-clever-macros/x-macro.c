#include <stdio.h>

/* The one and only list. */
#define FRUITS(X) \
    X(APPLE, 120) \
    X(BANANA, 80) \
    X(CHERRY, 5)

#define AS_ENUM(name, grams) FRUIT_ ## name,
#define AS_TEXT(name, grams) [FRUIT_ ## name] = #name,
#define AS_GRAMS(name, grams) [FRUIT_ ## name] = (grams),

enum fruit { FRUITS(AS_ENUM) FRUIT_COUNT };

static const char *const fruit_names[] = { FRUITS(AS_TEXT) };
static const int fruit_grams[] = { FRUITS(AS_GRAMS) };

int main(void)
{
    for (int i = 0; i < FRUIT_COUNT; i++) {
        printf("%d %s %d g\n", i, fruit_names[i], fruit_grams[i]);
    }
    return 0;
}
