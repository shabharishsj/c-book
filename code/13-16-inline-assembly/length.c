#define TEN "\n\n\n\n\n\n\n\n\n\n"

#if defined(LONG)
#define NOTHING TEN TEN TEN TEN
#else
#define NOTHING ""
#endif

#if defined(WITH_INLINE)
#define ASM __asm__ __inline__
#else
#define ASM __asm__
#endif

static int next(int x)
{
    ASM ("addl $1, %0" NOTHING : "+r" (x) : : "cc");
    return x;
}

int one(int x)
{
    return next(x) * 3;
}

int two(int x)
{
    return next(x) * 5;
}
