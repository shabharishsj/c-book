#!/bin/bash
# Runs all checks. Ends with 0 only if everything is all right.
set -euo pipefail

step() { echo "== $1"; }

step "layout"
clang-format --dry-run -Werror ./*.c ./*.h

step "build without warnings"
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
    test.c count.c -o /tmp/count-test

step "tests"
/tmp/count-test

step "tests with sanitizers"
gcc -std=c17 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
    test.c count.c -o /tmp/count-test-san
/tmp/count-test-san

step "static analysis"
cppcheck --quiet --error-exitcode=1 --enable=warning,style count.c

echo "ALL CHECKS PASSED"
