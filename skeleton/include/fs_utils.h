#ifndef FS_UTILS_H
#define FS_UTILS_H

#include <stdint.h>
#include <string.h>
#include "error.h"

#define BLOCK_SIZE 1024

void clear_block(uint8_t *block);
int is_block_empty(uint8_t *block);
void set_bitmap(uint8_t *bitmap, int index);
void clear_bitmap(uint8_t *bitmap, int index);
int get_bitmap(uint8_t *bitmap, int index);
int find_free_bitmap(uint8_t *bitmap, int total_blocks);

#endif
