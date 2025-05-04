#include <string.h>
#include <stdio.h>
#include "fs_utils.h"
#include "../include/error.h"

// Remplit un bloc de données avec des zéros
void clear_block(uint8_t *block) {
    memset(block, 0, BLOCK_SIZE);
}

// Vérifie si un bloc est entièrement vide (rempli de zéros)
int is_block_empty(uint8_t *block) {
    for (int i = 0; i < BLOCK_SIZE; i++) {
        if (block[i] != 0) return 0;
    }
    return 1;
}

// Marque un bit dans le bitmap comme alloué (1)
void set_bitmap(uint8_t *bitmap, int index) {
    // bitmap[index / 8] |= (1 << (index % 8));
    int byte_index = index / 8;
    int bit_index = index % 8;
    fprintf(stderr, "Setting bit %d in byte %d (addr: %p)\n", 
            bit_index, byte_index, &bitmap[byte_index]);
    
    fprintf(stderr, "About to modify bitmap at byte %d\n", byte_index);
    bitmap[byte_index] |= (1 << bit_index);
    fprintf(stderr, "Modified bitmap successfully\n");
}

// Marque un bit dans le bitmap comme libre (0)
void clear_bitmap(uint8_t *bitmap, int index) {
    bitmap[index / 8] &= ~(1 << (index % 8));
}

// Vérifie si un bloc est occupé (1) ou libre (0)
int get_bitmap(uint8_t *bitmap, int index) {
    return (bitmap[index / 8] >> (index % 8)) & 1;
}

// Trouve le premier bloc libre dans le bitmap
int find_free_bitmap(uint8_t *bitmap, int total_blocks) {
    if (bitmap == NULL || total_blocks <= 0) return ERR_INVALID_ARGUMENT;

    for (int i = 0; i < total_blocks; i++) {
        if (!get_bitmap(bitmap, i)) return i;
    }
    return vdisk_ENOSPACE;
}
