CC := gcc
CFLAGS := -std=c17 -Wall -Wextra -g -Iinclude
SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)

build/diary: $(OBJECTS)
	$(CC) $^ -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p $@
