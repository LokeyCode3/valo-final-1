# Valorant Client Makefile for Windows (MinGW/MSYS2)
# Requires: MinGW-w64, OpenSSL, Bcrypt support

CC = gcc
CFLAGS = -Wall -O2 -mwindows
LDFLAGS = -lws2_32 -lbcrypt -lopengl32
INCLUDES = -I../shared -I.

TARGET = valorant_client.exe
SRC = main.c
OBJ = $(SRC:.c=.o)

.PHONY: all clean build

all: build

build: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

# Build with MinGW
# Run with: make build
# Execute with: ./valorant_client.exe
