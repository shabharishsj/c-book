#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000, CONFIGURATION = 2, INTERFACE = 4, ENDPOINT = 5 };

static const char *class_name(unsigned int class)
{
    switch (class) {
    case 2:
        return " (communication)";
    case 3:
        return " (input device)";
    case 8:
        return " (memory)";
    case 10:
        return " (data)";
    default:
        return "";
    }
}

/* So long must a descriptor of this kind be at least. */
static unsigned int least_length(unsigned int kind)
{
    return kind == CONFIGURATION || kind == INTERFACE ? 9 : kind == ENDPOINT ? 7 : 2;
}

static void print_endpoint(const unsigned int *d)
{
    static const char *const kinds[4] = {"control", "isochronous", "bulk", "interrupt"};

    printf("    endpoint %u %s, %s, %u bytes\n", d[2] & 15, d[2] & 0x80 ? "in" : "out",
           kinds[d[3] & 3], (d[4] | d[5] << 8) & 0x7FF);
}

int main(void)
{
    static unsigned int bytes[MOST];
    bool seen[256] = {false};
    char word[10];
    int count = 0;
    unsigned int promised = 0;
    unsigned int found = 0;

    while (scanf("%9s", word) == 1) {
        char *end = NULL;
        unsigned long n = strtoul(word, &end, 16);

        if (*end != '\0' || n > 0xFF || word[0] == '-' || count == MOST) {
            fprintf(stderr, "wrong\n");
            return 2;
        }
        bytes[count] = (unsigned int)n;
        count++;
    }
    for (int i = 0; i < count; i += (int)bytes[i]) {
        const unsigned int *d = bytes + i;

        if (count - i < 2 || d[0] < least_length(d[1]) || d[0] > (unsigned)(count - i)) {
            fprintf(stderr, "broken at byte %d\n", i);
            return 1;
        }
        if (i == 0 && d[1] != CONFIGURATION) {
            break;
        }
        if (d[1] == CONFIGURATION) {
            promised = d[4];
            printf("configuration: %u interfaces, %u mA\n", promised, d[8] * 2);
        } else if (d[1] == INTERFACE) {
            printf("  interface %u: class %u%s\n", d[2], d[5], class_name(d[5]));
            found += !seen[d[2]];
            seen[d[2]] = true;
        } else if (d[1] == ENDPOINT) {
            print_endpoint(d);
        }
    }
    if (count == 0 || bytes[1] != CONFIGURATION) {
        fprintf(stderr, "no configuration\n");
        return 1;
    }
    if (found != promised) {
        printf("%u interfaces promised, %u found\n", promised, found);
        return 1;
    }
    printf("ok\n");
    return 0;
}
