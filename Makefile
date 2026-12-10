CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
TARGET = sed_simplified
SOURCES = main.c command.c operations.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $(TARGET) $(OBJECTS) $(LDLIBS)

main.o: main.c operations.h command.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c main.c -o main.o

command.o: command.c command.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c command.c -o command.o

operations.o: operations.c operations.h command.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c operations.c -o operations.o

test: $(TARGET)
	sh test.sh

clean:
	$(RM) $(OBJECTS) $(TARGET)

.PHONY: all clean test
