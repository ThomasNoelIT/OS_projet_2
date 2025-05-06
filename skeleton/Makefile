CC = gcc
FLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE
LDFLAGS = -lbsd

SRC = main.c error.c vdisk/vdisk.c fs/fs_core.c fs/fs_api.c fs/fs_utils.c
OBJ = $(SRC:%.c=bin/%.o)
TARGET = bin/fs_test

DIRS = bin bin/fs bin/vdisk

DEFAULT_DISK_NAME = "disk_img.2"
DEFAULT_NUM_INODES = 64

DISK_NAME ?= $(DEFAULT_DISK_NAME)
NUM_INODES ?= $(DEFAULT_NUM_INODES)

all: $(DIRS) $(TARGET)

$(DIRS):
	mkdir -p $@

$(TARGET): $(OBJ)
	$(CC) $(FLAGS) $(OBJ) -o $@ $(LDFLAGS)

bin/%.o: %.c
	$(CC) $(FLAGS) -Iinclude -Ifs -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(DISK_NAME) $(NUM_INODES)

clean:
	rm -rf bin

.PHONY: all clean run
