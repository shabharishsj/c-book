#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "plugin.h"

enum { MOST = 10, LINE = 500 };

struct chain {
    void *libraries[MOST];
    const struct plugin *plugins[MOST];
    int count;
};

static bool add(struct chain *c, const char *file)
{
    const struct plugin *(*get_info)(void) = NULL;
    void *library = dlopen(file, RTLD_NOW);

    if (library == NULL) {
        fprintf(stderr, "ex5: %s\n", dlerror());
        return false;
    }
    c->libraries[c->count] = library;
    *(void **)&get_info = dlsym(library, "plugin_info");
    c->plugins[c->count] = get_info != NULL ? get_info() : NULL;
    c->count++;                                 /* from now on, it must be closed */
    if (get_info == NULL || c->plugins[c->count - 1]->version != PLUGIN_VERSION) {
        fprintf(stderr, "ex5: %s: not a plugin for this version\n", file);
        return false;
    }
    return true;
}

static void close_all(struct chain *c)
{
    while (c->count > 0) {
        c->count--;
        dlclose(c->libraries[c->count]);
    }
}

static void work(const struct chain *c)
{
    char line[LINE + 2];                        /* + '\n' and 0 */

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        for (int i = 0; i < c->count; i++) {
            c->plugins[i]->change(line);
        }
        printf("%s\n", line);
    }
}

int main(int argc, char *argv[])
{
    struct chain c = {.count = 0};
    bool ok = true;

    if (argc < 2 || argc > MOST + 1) {
        fprintf(stderr, "Usage: ex5 PLUGIN...\n");
        return 2;
    }
    for (int i = 1; i < argc && ok; i++) {
        ok = add(&c, argv[i]);
    }
    if (ok) {
        work(&c);
    }
    close_all(&c);
    return ok ? 0 : 1;
}
