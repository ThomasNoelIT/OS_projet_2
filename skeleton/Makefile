# Compiler & flags
CC = gcc
CFLAGS = -Wall -pedantic -std=c99 -Wextra -D_POSIX_SOURCE
LDFLAGS = -lbsd

# Répertoires
SRCDIRS = . fs vdisk
INCDIR = include
BINDIR = bin

# Rechercher tous les fichiers .c dans les sous-dossiers
SRC = $(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.c))

# Générer les chemins .o dans bin/
OBJ = $(patsubst %.c, $(BINDIR)/%.o, $(SRC))

# Cible finale
TARGET = $(BINDIR)/fs_test

# Dossiers bin à créer
DIRS = $(BINDIR) $(BINDIR)/fs $(BINDIR)/vdisk

# Paramètres par défaut
DEFAULT_DISK_NAME = "disk_img.2"
DEFAULT_NUM_INODES = 64

DISK_NAME ?= $(DEFAULT_DISK_NAME)
NUM_INODES ?= $(DEFAULT_NUM_INODES)

# Règles
all: $(DIRS) $(TARGET)

$(DIRS):
	mkdir -p $@

# Lier les objets
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

# Compiler chaque .c en .o dans bin/ avec les bons chemins
$(BINDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(INCDIR) -Ifs -c $< -o $@

# Exécuter avec disque et nombre d'inodes
run: $(TARGET)
	./$(TARGET) $(DISK_NAME) $(NUM_INODES)

# Nettoyage
clean:
	rm -rf $(BINDIR)

.PHONY: all clean run
