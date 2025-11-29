# Makefile for megalink native macOS build
VERSION=1.0.0

CC=clang
CFLAGS=-Wall -Wextra -O2 -DMEGALINK_VERSION=\"$(VERSION)\"
LDFLAGS=
SOURCES=$(wildcard *.c)
OBJECTS=$(SOURCES:.c=.o)
TARGET=megalink

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
