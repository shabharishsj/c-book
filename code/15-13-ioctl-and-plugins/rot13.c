#include "plugin.h"

static void change(char *text)
{
    for (; *text != '\0'; text++) {
        if (*text >= 'a' && *text <= 'z') {
            *text = (char)('a' + (*text - 'a' + 13) % 26);
        } else if (*text >= 'A' && *text <= 'Z') {
            *text = (char)('A' + (*text - 'A' + 13) % 26);
        }
    }
}

const struct plugin *plugin_info(void)
{
    static const struct plugin info = {
        .version = PLUGIN_VERSION, .name = "rot13",
        .help = "each letter 13 places further", .change = change
    };

    return &info;
}
