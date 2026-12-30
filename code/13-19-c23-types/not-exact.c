#include <stdint.h>

int measure(void);

constexpr uint8_t LIMIT = 300;
constexpr int START = 1.5;
constexpr int NOW = measure();

int main(void)
{
    return LIMIT + START + NOW;
}
