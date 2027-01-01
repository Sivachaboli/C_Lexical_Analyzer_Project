CC = clang
CFLAGS = -std=c11 -Wall -Wextra -pedantic
TARGET = lexer
SOURCES = main.c lexer.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

main.o: main.c lexer.h
	$(CC) $(CFLAGS) -c main.c

lexer.o: lexer.c lexer.h
	$(CC) $(CFLAGS) -c lexer.c

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
