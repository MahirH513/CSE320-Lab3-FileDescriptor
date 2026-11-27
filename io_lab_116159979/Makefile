CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Werror

SOURCES := $(wildcard *.c)
PROGRAMS := $(SOURCES:.c=)

.PHONY: all clean

all: $(PROGRAMS)

%: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

clean:
	rm -f $(PROGRAMS)
