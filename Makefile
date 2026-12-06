CC      ?= cc
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -Wpedantic
LDLIBS  := -lm

TARGET  := raytracer
SRCS    := $(wildcard src/*.c)
OBJS    := $(SRCS:.c=.o)

.PHONY: all clean debug test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

src/%.o: src/%.c $(wildcard src/*.h)
	$(CC) $(CFLAGS) -c -o $@ $<

# Rebuild with AddressSanitizer and UBSan for local debugging.
debug: CFLAGS := -std=c99 -g -O0 -Wall -Wextra -Wpedantic -fsanitize=address,undefined
debug: clean $(TARGET)

test: $(TARGET)
	sh tests/run_tests.sh ./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)
