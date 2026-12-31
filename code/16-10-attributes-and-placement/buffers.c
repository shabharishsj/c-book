#include <stdint.h>

char small;
_Alignas(32) uint8_t receive_buffer[100];
__attribute__((aligned(32))) uint8_t send_buffer[100];
