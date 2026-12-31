#include <linux/rtc.h>
#include <stdio.h>
#include <sys/ioctl.h>

int main(void)
{
    unsigned long n = RTC_RD_TIME;      /* _IOR('p', 0x09, struct rtc_time) */

    printf("number    0x%08lx\n", n);
    printf("direction %s\n", _IOC_DIR(n) == _IOC_READ ? "from the driver to me" : "other");
    printf("size      %lu, and sizeof is %zu\n", _IOC_SIZE(n), sizeof(struct rtc_time));
    printf("kind      '%c'\n", (int)_IOC_TYPE(n));
    printf("running   %lu\n", _IOC_NR(n));
    return 0;
}
