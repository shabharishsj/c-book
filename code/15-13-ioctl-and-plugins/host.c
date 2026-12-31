#include <dlfcn.h>
#include <stdio.h>
#include "plugin.h"

/* NULL if it cannot be used, with a message. */
static const struct plugin *load(const char *file)
{
    void *library = dlopen(file, RTLD_NOW);
    const struct plugin *(*get_info)(void) = NULL;

    if (library == NULL) {
        fprintf(stderr, "%s\n", dlerror());
        return NULL;
    }
    *(void **)&get_info = dlsym(library, "plugin_info");
    if (get_info == NULL) {
        fprintf(stderr, "%s: this is not a plugin\n", file);
        dlclose(library);
        return NULL;
    }

    const struct plugin *p = get_info();

    if (p->version != PLUGIN_VERSION) {
        fprintf(stderr, "%s: version %d, but I need %d\n", file, p->version, PLUGIN_VERSION);
        dlclose(library);
        return NULL;
    }
    return p;                   /* the library stays loaded until the end */
}

int main(int argc, char *argv[])
{
    char text[] = "Hello Plugin";

    for (int i = 1; i < argc; i++) {
        const struct plugin *p = load(argv[i]);

        if (p != NULL) {
            p->change(text);
            printf("%-8s %-32s %s\n", p->name, p->help, text);
        }
    }
    return 0;
}
