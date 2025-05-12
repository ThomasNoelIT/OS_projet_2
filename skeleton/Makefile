# Compiler & flags
CC = gcc
CFLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE
LDFLAGS = -lbsd

# Répertoires
SRCDIRS = . fs vdisk
INCDIR = include
BINDIR = bin

# Fichiers sources communs
COMMON_SRC = $(foreach dir,$(SRCDIRS),$(filter-out ./main.c ./test.c, $(wildcard $(dir)/*.c)))

# Objets communs
COMMON_OBJ = $(patsubst %.c,$(BINDIR)/%.o,$(COMMON_SRC))

# Objets spécifiques
MAIN_OBJ = $(BINDIR)/main.o
TEST_OBJ = $(BINDIR)/test.o

# Cibles finales
MAIN_TARGET = $(BINDIR)/fs_main
TEST_TARGET = $(BINDIR)/fs_test

# Dossiers bin à créer
DIRS = $(BINDIR) $(BINDIR)/fs $(BINDIR)/vdisk

# Paramètres par défaut
DEFAULT_DISK_NAME = "disk_img.2"
DEFAULT_NUM_INODES = 64

DISK_NAME ?= $(DEFAULT_DISK_NAME)
NUM_INODES ?= $(DEFAULT_NUM_INODES)

# Règle par défaut
all: $(MAIN_TARGET)

# Dossiers bin/
$(DIRS):
	mkdir -p $@

# Compilation objets communs
$(BINDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(INCDIR) -Ifs -c $< -o $@

# Cibles exécutables
$(MAIN_TARGET): $(DIRS) $(COMMON_OBJ) $(MAIN_OBJ)
	$(CC) $(CFLAGS) $(COMMON_OBJ) $(MAIN_OBJ) -o $@ $(LDFLAGS)

$(TEST_TARGET): $(DIRS) $(COMMON_OBJ) $(TEST_OBJ)
	$(CC) $(CFLAGS) $(COMMON_OBJ) $(TEST_OBJ) -o $@ $(LDFLAGS)

# Cibles spécifiques
run: $(MAIN_TARGET)
	./$(MAIN_TARGET) $(DISK_NAME) $(NUM_INODES)

test: $(TEST_TARGET)
	./$(TEST_TARGET) $(DISK_NAME) $(NUM_INODES)

# Nettoyage
clean:
	rm -rf $(BINDIR)

.PHONY: all clean run test
