#ifndef PLUGIN_H
#define PLUGIN_H

#include <stddef.h>

/* Increase this with every change of struct plugin. */
enum { PLUGIN_VERSION = 1 };

struct plugin {
    int version;                /* must be PLUGIN_VERSION. Always the first member */
    const char *name;
    const char *help;
    void (*change)(char *text);         /* must not make it longer */
};

/* Each plugin has exactly one public function with this name. */
const struct plugin *plugin_info(void);

#endif
