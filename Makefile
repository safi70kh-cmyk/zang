CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude
LDLIBS ?= -lm

TARGET := zang
SOURCES := src/main.c src/lexer.c src/parser.c src/variables.c
OBJECTS := $(SOURCES:.c=.o)

.PHONY: all clean test examples

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) $(LDLIBS) -o $@

src/%.o: src/%.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	sh tests/run_tests.sh

examples: $(TARGET)
	@for file in examples/*.zng; do echo "--- $$file"; ./$(TARGET) "$$file" || exit 1; done

clean:
	rm -f $(OBJECTS) $(TARGET) lexer_test
