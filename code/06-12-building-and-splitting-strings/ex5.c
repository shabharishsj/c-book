#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool append(char *to, size_t size, size_t *used, const char *text, size_t length)
{
    int n = snprintf(to + *used, size - *used, "%.*s", (int)length, text);

    if (n < 0 || (size_t)n >= size - *used) {
        return false;
    }
    *used += (size_t)n;
    return true;
}

static const char *find_value(const char *name, size_t length, const char *const names[],
                              const char *const values[], size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (strlen(names[i]) == length && strncmp(names[i], name, length) == 0) {
            return values[i];
        }
    }
    return NULL;
}

bool fill_in(char *to, size_t size, const char *form,
             const char *const names[], const char *const values[], size_t count)
{
    size_t used = 0;

    assert(size > 0);
    to[0] = '\0';
    while (*form != '\0') {
        if (*form != '{') {
            if (!append(to, size, &used, form, 1)) {
                return false;
            }
            form++;
            continue;
        }

        const char *end = strchr(form, '}');

        if (end == NULL) {
            return false;
        }

        size_t length = (size_t)(end - form - 1);
        const char *value = find_value(form + 1, length, names, values, count);
        bool ok = value != NULL ? append(to, size, &used, value, strlen(value))
                                : append(to, size, &used, form, length + 2);

        if (!ok) {
            return false;
        }
        form = end + 1;
    }
    return true;
}

int main(void)
{
    const char *const names[] = {"name", "number", "price"};
    const char *const values[] = {"Ada", "42", "12.05"};
    char letter[80] = "";
    char small[4] = "";

    assert(fill_in(small, sizeof small, "{name}", names, values, 3));
    assert(strcmp(small, "Ada") == 0);
    assert(!fill_in(small, sizeof small, "{name}!", names, values, 3));
    assert(!fill_in(letter, sizeof letter, "{name", names, values, 3));

    if (fill_in(letter, sizeof letter, "Dear {name}, your order {number} costs {price}. {thanks}",
                names, values, 3)) {
        printf("%s\n", letter);
    }
    return 0;
}
