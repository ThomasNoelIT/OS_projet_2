
#include "../include/fs_core_delete.h"

int fs_core_delete(DISK *disk, int inode_num, int total_inodes, uint8_t *inode_bitmap)
{
    uint8_t block_buffer[BLOCK_SIZE];
    uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
    uint32_t inode_block = 1 + (inode_num / inodes_per_block);
    uint32_t inode_offset = (inode_num % inodes_per_block) * sizeof(inode_t);

    uint32_t total_blocks = fs_get_num_blocks();
    uint32_t block_bitmap_size = (total_blocks + 7) / 8;
    uint32_t inode_bitmap_size = (total_inodes + 7) / 8;

    uint8_t *local_block_bitmap = malloc(block_bitmap_size);
    uint8_t *local_inode_bitmap = malloc(inode_bitmap_size);

    if (local_block_bitmap == NULL || local_inode_bitmap == NULL)
    {
        if (local_block_bitmap)
        {
            free(local_block_bitmap);
        }
        if (local_inode_bitmap)
        {
            free(local_inode_bitmap);
        }
        return ERR_MEMORY_ALLOCATION;
    }

    memcpy(local_block_bitmap, block_bitmap, block_bitmap_size);
    memcpy(local_inode_bitmap, inode_bitmap, inode_bitmap_size);

    int res = vdisk_read(disk, inode_block, block_buffer);
    if (res != 0)
    {
        return res;
    }
    inode_t inode;
    memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
    if (inode.valid != 1)
    {
        return ERR_INODE_NOT_IN_USE;
    }

    for (int i = 0; i < 4; i++)
    {
        if (inode.direct[i] != 0)
        {
            clear_bitmap(local_block_bitmap, inode.direct[i]);
        }
    }
    uint8_t indirect_buffer[BLOCK_SIZE];
    if (inode.indirect1 != 0)
    {
        clear_bitmap(local_block_bitmap, inode.indirect1);

        res = vdisk_read(disk, inode.indirect1, indirect_buffer);

        uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
        for (uint32_t i = 0; i < BLOCK_SIZE / sizeof(uint32_t); i++)
        {
            if (block_ptrs[i] != 0)
            {
                clear_bitmap(local_block_bitmap, block_ptrs[i]);
            }
        }
    }
    if (inode.indirect2 != 0)
    {
        clear_bitmap(local_block_bitmap, inode.indirect2);

        res = vdisk_read(disk, inode.indirect2, indirect_buffer);

        uint32_t *indirect_ptrs = (uint32_t *)indirect_buffer;
        for (uint32_t i = 0; i < BLOCK_SIZE / sizeof(uint32_t); i++)
        {
            if (indirect_ptrs[i] != 0)
            {
                clear_bitmap(local_block_bitmap, indirect_ptrs[i]);
                res = vdisk_read(disk, indirect_ptrs[i], indirect_buffer);
                if (res == 0)
                {
                    uint32_t *block_ptrs = (uint32_t *)indirect_ptrs;
                    for (uint32_t j = 0; j < BLOCK_SIZE / sizeof(uint32_t); j++)
                    {
                        clear_bitmap(local_block_bitmap, block_ptrs[j]);
                    }
                }
            }
        }
    }
    inode.valid = 0;
    inode.size = 0;
    clear_bitmap(local_inode_bitmap, inode_num);
    memcpy(block_buffer + inode_offset, &inode, sizeof(inode_t));
    res = vdisk_write(disk, inode_block, block_buffer);
    if (res != 0)
    {
        return res;
    }
    memcpy(block_bitmap, local_block_bitmap, block_bitmap_size);
    memcpy(inode_bitmap, local_inode_bitmap, inode_bitmap_size);
    free(local_block_bitmap);
    free(local_inode_bitmap);
    vdisk_sync(disk);

    return 0;
}