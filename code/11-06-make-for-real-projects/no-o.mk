CC := gcc

build/%.o: src/%.c
	$(CC) -Iinclude -c $<
