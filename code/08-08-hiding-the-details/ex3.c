#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct bank;

struct bank *bank_new(void);
void bank_free(struct bank *b);
void bank_put(struct bank *b, int cents);
bool bank_take(struct bank *b, int cents);
int bank_cents(const struct bank *b);

int main(void)
{
    struct bank *b = bank_new();

    if (b == NULL) {
        return 1;
    }
    bank_put(b, 50);
    printf("%d\n", bank_cents(b));
    if (!bank_take(b, 80)) {
        printf("refused\n");
    }
    printf("%d\n", bank_cents(b));
    bank_free(b);
    return 0;
}

struct bank {
    int cents;
};

struct bank *bank_new(void)
{
    return calloc(1, sizeof(struct bank));
}

void bank_free(struct bank *b)
{
    free(b);
}

void bank_put(struct bank *b, int cents)
{
    if (cents > 0) {
        b->cents += cents;
    }
}

bool bank_take(struct bank *b, int cents)
{
    if (cents < 0 || cents > b->cents) {
        return false;
    }
    b->cents -= cents;
    return true;
}

int bank_cents(const struct bank *b)
{
    return b->cents;
}
