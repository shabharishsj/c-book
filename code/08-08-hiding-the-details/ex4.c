#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct stack;

struct stack *stack_new(void);                  /* NULL if there is no memory */
void stack_free(struct stack *s);
bool stack_push(struct stack *s, int value);    /* false if there is no memory */
bool stack_pop(struct stack *s, int *value);    /* false if it is empty */
size_t stack_count(const struct stack *s);

int main(void)
{
    struct stack *s = stack_new();
    int value = 0;

    if (s == NULL) {
        return 1;
    }
    assert(!stack_pop(s, &value));
    for (int i = 1; i <= 100; i++) {
        if (!stack_push(s, i)) {
            stack_free(s);
            return 1;
        }
    }
    assert(stack_count(s) == 100);
    for (int i = 0; i < 3 && stack_pop(s, &value); i++) {
        printf("%d%s", value, i < 2 ? " " : "\n");
    }
    printf("%zu left\n", stack_count(s));
    stack_free(s);
    return 0;
}

/* ---- the inside ---- */

struct stack {
    int *items;
    size_t count;
    size_t capacity;
};

struct stack *stack_new(void)
{
    return calloc(1, sizeof(struct stack));
}

void stack_free(struct stack *s)
{
    if (s != NULL) {
        free(s->items);
        free(s);
    }
}

bool stack_push(struct stack *s, int value)
{
    if (s->count == s->capacity) {
        size_t capacity = s->capacity == 0 ? 8 : s->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *s->items) {
            return false;
        }

        int *larger = realloc(s->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        s->items = larger;
        s->capacity = capacity;
    }
    s->items[s->count] = value;
    s->count++;
    return true;
}

bool stack_pop(struct stack *s, int *value)
{
    if (s->count == 0) {
        return false;
    }
    s->count--;
    *value = s->items[s->count];
    return true;
}

size_t stack_count(const struct stack *s)
{
    return s->count;
}
