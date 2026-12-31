#ifndef BARRIER_H
#define BARRIER_H

/* Only for the compiler. No instruction. */
static inline void barrier_compiler(void)
{
    __asm__ volatile ("" : : : "memory");
}

/* The order: all accesses before it come before all accesses after it. */
static inline void barrier_order(void)
{
    __asm__ volatile ("dmb" : : : "memory");
}

/* Wait until all accesses before it are finished. */
static inline void barrier_finish(void)
{
    __asm__ volatile ("dsb" : : : "memory");
}

/* From the next instruction on, all changes of the core's settings hold. */
static inline void barrier_restart(void)
{
    __asm__ volatile ("dsb\n\tisb" : : : "memory");
}

#endif
