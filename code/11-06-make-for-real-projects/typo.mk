build/%.o: source/%.c
	gcc -c $< -o $@

build/diary: build/main.o build/diary.o
	gcc $^ -o $@
