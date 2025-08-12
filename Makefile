
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g

SRC = src/main.c src/filesystem.c src/tree.c src/compression.c src/utils.c
OBJ = $(SRC:.c=.o)
BIN = battlefs

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(BIN)

.PHONY: all clean
