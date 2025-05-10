#include "../include/fs_core_read.h"

int fs_core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset, int total_inodes, uint8_t *inode_bitmap)

{
    if (inode_num < 0 || inode_num >= total_inodes)
    {
        return ERR_INODE_NOT_FOUND;
    }

    if (!get_bitmap(inode_bitmap, inode_num))
    {
        return ERR_INODE_NOT_FOUND;
    }

    uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
    uint32_t inode_block = 1 + (inode_num / inodes_per_block);
    uint32_t inode_offset = inode_num % inodes_per_block;

    uint8_t block_buffer[BLOCK_SIZE];
    int res = vdisk_read(disk, inode_block, block_buffer);
    if (res != 0)
    {
        return res;
    }

    inode_t *inode = (inode_t *)(block_buffer + (inode_offset * sizeof(inode_t)));

    if ((uint32_t)offset >= inode->size)
    {
        return 0;
    }

    uint32_t bytes_to_read = len;
    if ((uint32_t)offset + bytes_to_read > inode->size)
    {
        bytes_to_read = inode->size - offset;
    }

    uint32_t ptrs_per_block = BLOCK_SIZE / sizeof(uint32_t);
    uint32_t direct_blocks = 4;
    uint32_t indirect1_blocks = ptrs_per_block;
    uint32_t indirect2_blocks = ptrs_per_block * ptrs_per_block;

    uint32_t start_block = offset / BLOCK_SIZE;
    uint32_t end_block = (offset + bytes_to_read - 1) / BLOCK_SIZE;

    printf("DEBUG: Reading from logical blocks %u to %u\n", start_block, end_block);

    uint32_t bytes_read = 0;
    uint8_t temp_buffer[BLOCK_SIZE];

    for (uint32_t logical_block = start_block;
         logical_block <= end_block && bytes_read < bytes_to_read;
         logical_block++)
    {
        uint32_t physical_block = 0;

        if (logical_block < direct_blocks)
        {
            // Direct block
            physical_block = inode->direct[logical_block];
            printf("DEBUG: Logical block %u maps to direct block %u\n",
                   logical_block, physical_block);
        }
        else if (logical_block < direct_blocks + indirect1_blocks)
        {
            // Indirect1 block
            if (inode->indirect1 == 0)
            {
                printf("DEBUG: No indirect1 pointer for logical block %u\n", logical_block);
                break;
            }

            uint32_t indirect_idx = logical_block - direct_blocks;

            res = vdisk_read(disk, inode->indirect1, temp_buffer);
            if (res != 0)
            {
                printf("DEBUG: Error reading indirect1 block: %d\n", res);
                break;
            }

            uint32_t *block_ptrs = (uint32_t *)temp_buffer;
            physical_block = block_ptrs[indirect_idx];

            printf("DEBUG: Logical block %u maps to indirect1[%u] = %u\n",
                   logical_block, indirect_idx, physical_block);
        }
        else if (logical_block < direct_blocks + indirect1_blocks + indirect2_blocks)
        {
            // Indirect2 block
            if (inode->indirect2 == 0)
            {
                printf("DEBUG: No indirect2 pointer for logical block %u\n", logical_block);
                break;
            }

            uint32_t indirect2_offset = logical_block - (direct_blocks + indirect1_blocks);
            uint32_t indirect2_idx = indirect2_offset / ptrs_per_block;
            uint32_t indirect_idx = indirect2_offset % ptrs_per_block;

            // Doubly indirect block
            res = vdisk_read(disk, inode->indirect2, temp_buffer);
            if (res != 0)
            {
                printf("DEBUG: Error reading indirect2 block: %d\n", res);
                break;
            }

            uint32_t *indirect_ptrs = (uint32_t *)temp_buffer;
            uint32_t indirect_block = indirect_ptrs[indirect2_idx];

            if (indirect_block == 0)
            {
                printf("DEBUG: No indirect block at indirect2[%u] for logical block %u\n",
                       indirect2_idx, logical_block);
                break;
            }

            // Read the indirect block pointed to by the entry in the indirect2 block
            uint8_t indirect_buffer[BLOCK_SIZE];
            res = vdisk_read(disk, indirect_block, indirect_buffer);
            if (res != 0)
            {
                printf("DEBUG: Error reading indirect block %u: %d\n", indirect_block, res);
                break;
            }

            uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
            physical_block = block_ptrs[indirect_idx];

            printf("DEBUG: Logical block %u maps to indirect2[%u][%u] = %u\n",
                   logical_block, indirect2_idx, indirect_idx, physical_block);
        }
        if (physical_block == 0)
        {
            printf("DEBUG: Physical block for logical block %u is 0 (not allocated)\n",
                   logical_block);
            continue;
        }

        // Read the data block
        res = vdisk_read(disk, physical_block, temp_buffer);
        if (res != 0)
        {
            printf("DEBUG: Error reading data block %u: %d\n", physical_block, res);
            break;
        }
        uint32_t block_offset = 0;
        if (logical_block == start_block)
        {
            block_offset = offset % BLOCK_SIZE;
        }

        uint32_t block_available = BLOCK_SIZE - block_offset;
        int block_bytes_to_read = (bytes_to_read - bytes_read < block_available) ? (bytes_to_read - bytes_read) : block_available;

        printf("DEBUG: Reading %d bytes from block %u (offset %u)\n",
               block_bytes_to_read, physical_block, block_offset);

        // Copy data from this block
        memcpy(data + bytes_read, temp_buffer + block_offset, block_bytes_to_read);
        bytes_read += block_bytes_to_read;
    }
    printf("DEBUG: Total bytes read: %d\n", bytes_read);
    return bytes_read;
}