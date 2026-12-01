CC 		= gcc
CFLAGS 	= -std=c11 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS = -Llib -Wl,-rpath,'$$ORIGIN/lib'
LDLIBS 	= -libge -lm

FONTES	= $(wildcard src/*.c)
PROGRAMAS = $(patsubst src/%.c,bin/%,$(FONTES))

.PHONY: all clean

all: $(PROGRAMAS)
%: src/%.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS) -o $@
clean:
	rm -f $(PROGRAMAS)
