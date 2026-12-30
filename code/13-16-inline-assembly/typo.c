int next(int x)
{
    __asm__ ("addd $1, %0" : "+r" (x));
    return x;
}
