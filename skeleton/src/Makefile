# Compiler & flags
CC = gcc
CFLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE
LDFLAGS = -lbsd

# Source and include directories
SRCDIRS = . fs vdisk
INCDIR = include

# Source files excluding main.c
COMMON_SRC = $(foreach dir,$(SRCDIRS),$(filter-out ./main.c, $(wildcard $(dir)/*.c)))

# Object files
COMMON_OBJ = $(COMMON_SRC:.c=.o)
MAIN_OBJ = main.o

# Final binary name
TARGET = fs_test

# Default parameters
DEFAULT_DISK_NAME = "disk_img.2"
DEFAULT_NUM_INODES = 64
DISK_NAME ?= $(DEFAULT_DISK_NAME)
NUM_INODES ?= $(DEFAULT_NUM_INODES)

# Default target
all: $(TARGET)

# Generic rule to compile .c to .o
%.o: %.c
	$(CC) $(CFLAGS) -I$(INCDIR) -Ifs -c $< -o $@

# Link all objects into the final binary
$(TARGET): $(COMMON_OBJ) $(MAIN_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Run the program with optional parameters
run: $(TARGET)
	./$(TARGET) $(DISK_NAME) $(NUM_INODES)

# Clean object files and binary
clean:
	find . \( -name "*.o" -o -name "$(TARGET)" \) -delete

.PHONY: all clean run
