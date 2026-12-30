gcc -std=c17 -g bugs.c -o plain
gcc -std=c17 -g -fsanitize=address bugs.c -o asan
gcc -std=c17 -g -fsanitize=undefined -fno-sanitize-recover=all bugs.c -o ubsan

ask() {                         # ask COMMAND...: did it end with a failure?
    if "$@" > /dev/null 2>&1; then echo "-"; else echo "found"; fi
}

printf '%-28s %-6s %-6s %-6s %s\n' MISTAKE alone ASan UBSan Valgrind
for i in 1 2 3 4 5 6 7 8; do
    printf '%-28s %-6s %-6s %-6s %s\n' "$(./plain $i | head -n 1)" \
        "$(ask ./plain $i)" "$(ask ./asan $i)" "$(ask ./ubsan $i)" \
        "$(ask valgrind -q --leak-check=full --error-exitcode=1 ./plain $i)"
done
