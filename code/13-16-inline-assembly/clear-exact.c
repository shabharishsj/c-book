void clear(int *p)
{
    __asm__ ("movl $0, %0" : "=m" (*p));
}
