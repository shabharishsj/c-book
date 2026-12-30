mkdir shop && cd shop && git init -q
cat > test.sh << 'END'
#!/bin/sh
gcc price.c -o price || exit 125
[ "$(./price)" = 1250 ]
END
chmod +x test.sh
for i in $(seq 20); do
    value=1250
    message="Improve something, part $i"
    if [ "$i" -ge 13 ]; then value='1250 / 100 * 100'; fi
    if [ "$i" -eq 13 ]; then message="Round the price to whole euros"; fi
    cat > price.c << END
#include <stdio.h>

int main(void)
{
    printf("%d\n", $value);
    return 0;       /* version $i */
}
END
    git add . && git commit -q -m "$message"
done
