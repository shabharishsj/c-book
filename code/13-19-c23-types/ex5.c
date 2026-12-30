#include <stdint.h>
#include <stdio.h>

typedef unsigned _BitInt(24) code;

enum kind : uint8_t {
    KIND_KEY = 1,
    KIND_LIGHT = 2,
};

struct message {
    enum kind kind;
    uint8_t check;
    uint16_t value;
};

static_assert(sizeof(struct message) == 4);

static struct message take_apart(code number)
{
    auto bits = (unsigned int)number;

    return (struct message){
        .kind = (enum kind)(bits >> 20),
        .value = (uint16_t)((bits >> 8) & 0xFFF),
        .check = (uint8_t)(bits & 0xFF),
    };
}

static const char *kind_name(enum kind kind)
{
    switch (kind) {
    case KIND_KEY:   return "key";
    case KIND_LIGHT: return "light";
    }
    return "unknown";
}

int main(void)
{
    constexpr int MAX_STEPS = 1'000;
    constexpr unsigned int LARGEST = 0xFF'FFFF;
    unsigned int start = 0;
    unsigned int wanted = 0;

    if (scanf("%x %x", &start, &wanted) != 2 || start > LARGEST || wanted > LARGEST) {
        printf("not found\n");
        return 1;
    }

    code now = (code)start;
    int steps = 0;

    while (now != wanted) {
        if (steps == MAX_STEPS) {
            printf("not found\n");
            return 1;
        }
        now = (code)(now * 109u + 57u);
        steps++;
    }

    auto m = take_apart(now);

    printf("%d steps\n", steps);
    printf("kind %s, value %d, check %d\n", kind_name(m.kind), m.value, m.check);
    return 0;
}
