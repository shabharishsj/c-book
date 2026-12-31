#include "mpu.h"

#define MPU_CTRL (*(volatile uint32_t *)0xE000ED94)
#define MPU_RNR  (*(volatile uint32_t *)0xE000ED98)
#define MPU_RBAR (*(volatile uint32_t *)0xE000ED9C)
#define MPU_RASR (*(volatile uint32_t *)0xE000EDA0)
#define FAULT_SWITCHES (*(volatile uint32_t *)0xE000ED24)

enum { REGIONS = 8, SMALLEST = 32 };
enum { ON = 1u << 0, DEFAULT_FOR_PRIVILEGED = 1u << 2 };
enum { NEVER_EXECUTE = 1u << 28 };
enum { NORMAL_MEMORY = 1u << 17 };              /* may be cached (no matter on an M3) */

bool mpu_region(unsigned int number, uint32_t begin, uint32_t size, enum mpu_access access,
                bool execute)
{
    uint32_t n = 4;                             /* 2 to the power of 4 + 1 is 32 */

    if (number >= REGIONS || size < SMALLEST || (size & (size - 1)) != 0 || begin % size != 0) {
        return false;
    }
    while (size >> (n + 1) != 1) {
        n++;
    }
    MPU_RNR = number;
    MPU_RBAR = begin;
    MPU_RASR = (execute ? 0u : NEVER_EXECUTE) | (uint32_t)access << 24 | NORMAL_MEMORY | n << 1
               | ON;
    return true;
}

void mpu_start(void)
{
    FAULT_SWITCHES |= 1u << 16;                 /* MemManage as a fault of its own */
    MPU_CTRL = DEFAULT_FOR_PRIVILEGED | ON;
    __asm__ volatile ("dsb\n\tisb" : : : "memory");
}
