#!/bin/sh
# check.sh FILE: does ./total agree with awk?
right=$(awk -F';' '{ sum += $2 } END { print sum + 0 }' "$1")
ours=$(./total < "$1")
if [ "$right" = "$ours" ]; then
    echo "good"
else
    echo "BAD: $ours, should be $right"
    exit 1
fi
