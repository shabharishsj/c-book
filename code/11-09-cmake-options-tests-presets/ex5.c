#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_SETTINGS 50

struct setting {
    char name[40];
    char value[100];
};

static struct setting settings[MAX_SETTINGS];
static int setting_count = 0;

/* The value of the name with this length, or NULL. */
static const char *find(const char *name, size_t length)
{
    for (int i = 0; i < setting_count; i++) {
        if (strlen(settings[i].name) == length
            && strncmp(settings[i].name, name, length) == 0) {
            return settings[i].value;
        }
    }
    return NULL;
}

static bool is_true(const char *value)
{
    static const char *const no[] = {"0", "OFF", "NO", "FALSE", "N", ""};

    if (value == NULL) {
        return false;
    }
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) {
        if (strcmp(value, no[i]) == 0) {
            return false;
        }
    }
    return true;
}

static void read_settings(void)
{
    char line[300] = "";

    while (fgets(line, sizeof line, stdin) != NULL
           && strcmp(line, "---\n") != 0) {
        struct setting new_one = {"", ""};

        /* An empty value gives 1, and value stays empty. */
        if (sscanf(line, "%39[^=]=%99[^\n]", new_one.name, new_one.value) >= 1
            && strchr(line, '=') != NULL && setting_count < MAX_SETTINGS) {
            settings[setting_count] = new_one;
            setting_count++;
        }
    }
}

static void fill_in(const char *line)
{
    static const char allowed[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                  "abcdefghijklmnopqrstuvwxyz0123456789_";

    while (*line != '\0') {
        if (*line == '@') {
            size_t length = strspn(line + 1, allowed);

            if (length > 0 && line[1 + length] == '@') {
                const char *value = find(line + 1, length);

                printf("%s", value == NULL ? "" : value);
                line += length + 2;
                continue;
            }
        }
        putchar(*line);
        line++;
    }
}

int main(void)
{
    char line[300] = "";

    read_settings();
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[40] = "";

        if (sscanf(line, "#cmakedefine %39s", name) == 1) {
            if (is_true(find(name, strlen(name)))) {
                printf("#define %s\n", name);
            } else {
                printf("/* #undef %s */\n", name);
            }
        } else {
            fill_in(line);
        }
    }
    return 0;
}
