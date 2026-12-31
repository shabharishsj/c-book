#include <ctype.h>
#include "plugin.h"

static void change(char *text)
{
    for (; *text != '\0'; text++) {
        *text = (char)toupper((unsigned char)*text);
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "loud",
        .help = "everything in capital letters", .change = change
    };

    return &info;
}
