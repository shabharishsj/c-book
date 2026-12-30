int triple(int a)
{
    int helper;

    __asm__ ("movl %[a], %[helper]\n\t"
             "addl %[helper], %[a]\n\t"
             "addl %[helper], %[a]"
             : [a] "+r" (a), [helper] "=&r" (helper)
             :
             : "cc");
    return a;
}
