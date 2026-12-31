#include <string.h>
#include "plugin.h"

static void change(char *text)
{
    size_t length = strlen(text);

    for (size_t i = 0; i < length / 2; i++) {
        char c = text[i];

        text[i] = text[length - 1 - i];
        text[length - 1 - i] = c;
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "mirror",
        .help = "from back to front", .change = change
    };

    return &info;
}
