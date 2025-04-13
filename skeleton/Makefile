# FLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE


CC = gcc
FLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE
LDFLAGS = -lbsd

SRC = main.c error.c vdisk/vdisk.c
OBJ = $(SRC:.c=.o)
TARGET = fs_test

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(FLAGS) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(FLAGS) -Iinclude -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: clean run
