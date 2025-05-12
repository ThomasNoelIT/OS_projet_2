
#include "../include/fs_utils.h"

/* Fills a data block with zeros */
void clear_block(uint8_t *block)
{
    memset(block, 0, BLOCK_SIZE);
}

/* Checks if a block is completely empty (filled with zeros) */ 
int is_block_empty(uint8_t *block)
{
    for (int i = 0; i < BLOCK_SIZE; i++)
    {
        if (block[i] != 0)
            return 0;
    }
    return 1;
}

/* Marks a bit in the bitmap as allocated (1) */
void set_bitmap(uint8_t *bitmap, int index)
{
    bitmap[index / 8] |= (1 << (index % 8));
}

/* Marks a bit in the bitmap as free (0) */
void clear_bitmap(uint8_t *bitmap, int index)
{
    bitmap[index / 8] &= ~(1 << (index % 8));
}

/* Checks whether a block is occupied (1) or free (0) */
int get_bitmap(uint8_t *bitmap, int index)
{
    return (bitmap[index / 8] >> (index % 8)) & 1;
}

/* Find the first free block in the bitmap */
int find_free_bitmap(uint8_t *bitmap, int total_blocks)
{
    if (bitmap == NULL || total_blocks <= 0)
        return ERR_INVALID_ARGUMENT;

    for (int i = 0; i < total_blocks; i++)
    {
        if (!get_bitmap(bitmap, i))
            return i;
    }
    return vdisk_ENOSPACE;
}
