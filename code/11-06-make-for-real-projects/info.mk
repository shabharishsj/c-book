SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
$(info sources: $(SOURCES))
$(info objects: $(OBJECTS))

all:
