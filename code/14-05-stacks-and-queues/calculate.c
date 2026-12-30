#include <stdbool.h>
#include <stdio.h>

enum { DEPTH = 10 };

struct stack {
    double items[DEPTH];
    int count;
};

static bool push(struct stack *s, double value)
{
    if (s->count == DEPTH) {
        return false;
    }
    s->items[s->count++] = value;
    return true;
}

static bool pop(struct stack *s, double *value)
{
    if (s->count == 0) {
        return false;
    }
    *value = s->items[--s->count];
    return true;
}

/* Carries out one operator. false if a number is missing or the sign is unknown. */
static bool operate(struct stack *s, char sign)
{
    double right = 0.0;
    double left = 0.0;

    if (!pop(s, &right) || !pop(s, &left)) {
        return false;
    }
    switch (sign) {
    case '+': return push(s, left + right);
    case '-': return push(s, left - right);
    case '*': return push(s, left * right);
    default:  return false;
    }
}

int main(void)
{
    const char *const parts[] = {"3", "4", "+", "2", "*", "5", "-"};
    struct stack s = {.count = 0};

    for (int i = 0; i < 7; i++) {
        double number = 0.0;
        bool ok = sscanf(parts[i], "%lf", &number) == 1 ? push(&s, number)
                                                        : operate(&s, parts[i][0]);

        if (!ok) {
            printf("error at %s\n", parts[i]);
            return 1;
        }
        printf("%-3s", parts[i]);
        for (int k = 0; k < s.count; k++) {
            printf(" %g", s.items[k]);
        }
        printf("\n");
    }
    return 0;
}
