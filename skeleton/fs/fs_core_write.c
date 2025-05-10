#include "../include/fs_core_write.h"

int fs_core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset, int total_inodes, uint8_t *inode_bitmap)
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

    uint32_t end_pos = offset + len;
    uint32_t original_size = inode->size;
    uint32_t new_size = (end_pos > original_size) ? end_pos : original_size;

    uint32_t start_block = offset / BLOCK_SIZE;
    // uint32_t end_block = (end_pos - 1) / BLOCK_SIZE;

    uint32_t ptrs_per_block = BLOCK_SIZE / sizeof(uint32_t);
    uint32_t max_blocks = 4 + ptrs_per_block + ptrs_per_block * ptrs_per_block;
    uint32_t max_file_size = max_blocks * BLOCK_SIZE;

    if (end_pos > max_file_size)
    {
        len = max_file_size - offset;
        end_pos = max_file_size;
        new_size = (end_pos > original_size) ? end_pos : original_size;
        // end_block = (end_pos - 1) / BLOCK_SIZE;

        if (len <= 0)
        {
            return 0;
        }
    }

    int bytes_written = 0;
    uint32_t current_offset = offset;
    uint8_t temp_buffer[BLOCK_SIZE];

    for (uint32_t i = 0; i < 4 && bytes_written < len; i++)
    {
        if (start_block > i)
        {
            continue;
        }

        if (inode->direct[i] == 0)
        {
            int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
            if (free_block < 0)
            {
                if (bytes_written > 0)
                {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0)
            {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->direct[i] = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        res = vdisk_read(disk, inode->direct[i], temp_buffer);
        if (res != 0)
        {
            return bytes_written > 0 ? bytes_written : res;
        }

        uint32_t block_offset = current_offset % BLOCK_SIZE;
        uint32_t block_available = BLOCK_SIZE - block_offset;
        uint32_t block_bytes_to_write = ((uint32_t)(len - bytes_written) < block_available) ? (uint32_t)(len - bytes_written) : block_available;

        memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

        res = vdisk_write(disk, inode->direct[i], temp_buffer);
        if (res != 0)
        {
            return bytes_written > 0 ? bytes_written : res;
        }

        bytes_written += block_bytes_to_write;
        current_offset += block_bytes_to_write;
    }

    if (bytes_written < len)
    {
        uint32_t indirect_start_block = 4;

        if (inode->indirect1 == 0 && start_block <= indirect_start_block + ptrs_per_block - 1)
        {
            int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
            if (free_block < 0)
            {
                if (bytes_written > 0)
                {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0)
            {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->indirect1 = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        if (inode->indirect1 != 0)
        {
            uint8_t indirect_buffer[BLOCK_SIZE];
            res = vdisk_read(disk, inode->indirect1, indirect_buffer);
            if (res != 0)
            {
                return bytes_written > 0 ? bytes_written : res;
            }

            uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
            int buffer_modified = 0;

            for (uint32_t i = 0; i < ptrs_per_block && bytes_written < len; i++)
            {
                uint32_t logical_block = indirect_start_block + i;

                if (start_block > logical_block)
                {
                    continue;
                }

                if (block_ptrs[i] == 0)
                {
                    int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
                    if (free_block < 0)
                    {
                        if (buffer_modified)
                        {
                            vdisk_write(disk, inode->indirect1, indirect_buffer);
                        }
                        if (bytes_written > 0)
                        {
                            inode->size = new_size;
                            vdisk_write(disk, inode_block, block_buffer);
                            vdisk_sync(disk);
                        }
                        return bytes_written > 0 ? bytes_written : free_block;
                    }

                    clear_block(temp_buffer);
                    res = vdisk_write(disk, free_block, temp_buffer);
                    if (res != 0)
                    {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    block_ptrs[i] = free_block;
                    buffer_modified = 1;
                    set_bitmap(block_bitmap, free_block);
                }

                res = vdisk_read(disk, block_ptrs[i], temp_buffer);
                if (res != 0)
                {
                    return bytes_written > 0 ? bytes_written : res;
                }

                uint32_t block_offset = current_offset % BLOCK_SIZE;
                uint32_t block_available = BLOCK_SIZE - block_offset;
                uint32_t block_bytes_to_write = ((uint32_t)(len - bytes_written) < block_available) ? (uint32_t)(len - bytes_written) : block_available;

                memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

                res = vdisk_write(disk, block_ptrs[i], temp_buffer);
                if (res != 0)
                {
                    return bytes_written > 0 ? bytes_written : res;
                }

                bytes_written += block_bytes_to_write;
                current_offset += block_bytes_to_write;
            }

            if (buffer_modified)
            {
                res = vdisk_write(disk, inode->indirect1, indirect_buffer);
                if (res != 0)
                {
                    return bytes_written > 0 ? bytes_written : res;
                }
            }
        }
    }

    if (bytes_written < len)
    {
        uint32_t indirect2_start_block = 4 + ptrs_per_block;

        if (inode->indirect2 == 0 && start_block <= indirect2_start_block + ptrs_per_block * ptrs_per_block - 1)
        {
            int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
            if (free_block < 0)
            {
                if (bytes_written > 0)
                {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0)
            {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->indirect2 = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        if (inode->indirect2 != 0)
        {
            uint8_t doubly_indirect_buffer[BLOCK_SIZE];
            res = vdisk_read(disk, inode->indirect2, doubly_indirect_buffer);
            if (res != 0)
            {
                return bytes_written > 0 ? bytes_written : res;
            }

            uint32_t *indirect_ptrs = (uint32_t *)doubly_indirect_buffer;
            int buffer_modified = 0;

            for (uint32_t i = 0; i < ptrs_per_block && bytes_written < len; i++)
            {
                uint32_t start_logical_block = indirect2_start_block + i * ptrs_per_block;
                uint32_t end_logical_block = start_logical_block + ptrs_per_block - 1;

                if (start_block > end_logical_block)
                {
                    continue;
                }

                if (indirect_ptrs[i] == 0)
                {
                    int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
                    if (free_block < 0)
                    {
                        if (buffer_modified)
                        {
                            vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                        }
                        if (bytes_written > 0)
                        {
                            inode->size = new_size;
                            vdisk_write(disk, inode_block, block_buffer);
                            vdisk_sync(disk);
                        }
                        return bytes_written > 0 ? bytes_written : free_block;
                    }

                    clear_block(temp_buffer);
                    res = vdisk_write(disk, free_block, temp_buffer);
                    if (res != 0)
                    {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    indirect_ptrs[i] = free_block;
                    buffer_modified = 1;
                    set_bitmap(block_bitmap, free_block);
                }

                uint8_t indirect_buffer[BLOCK_SIZE];
                res = vdisk_read(disk, indirect_ptrs[i], indirect_buffer);
                if (res != 0)
                {
                    return bytes_written > 0 ? bytes_written : res;
                }

                uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
                int indirect_buffer_modified = 0;

                for (uint32_t j = 0; j < ptrs_per_block && bytes_written < len; j++)
                {
                    uint32_t logical_block = start_logical_block + j;

                    if (start_block > logical_block)
                    {
                        continue; // Skip blocks before our starting offset
                    }

                    if (block_ptrs[j] == 0)
                    {
                        int free_block = find_free_bitmap(block_bitmap, fs_get_num_blocks());
                        if (free_block < 0)
                        {
                            if (indirect_buffer_modified)
                            {
                                vdisk_write(disk, indirect_ptrs[i], indirect_buffer);
                            }
                            if (buffer_modified)
                            {
                                vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                            }
                            if (bytes_written > 0)
                            {
                                inode->size = new_size;
                                vdisk_write(disk, inode_block, block_buffer);
                                vdisk_sync(disk);
                            }
                            return bytes_written > 0 ? bytes_written : free_block;
                        }

                        clear_block(temp_buffer);
                        res = vdisk_write(disk, free_block, temp_buffer);
                        if (res != 0)
                        {
                            return bytes_written > 0 ? bytes_written : res;
                        }

                        block_ptrs[j] = free_block;
                        indirect_buffer_modified = 1;
                        set_bitmap(block_bitmap, free_block);
                    }

                    res = vdisk_read(disk, block_ptrs[j], temp_buffer);
                    if (res != 0)
                    {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    uint32_t block_offset = current_offset % BLOCK_SIZE;
                    uint32_t block_available = BLOCK_SIZE - block_offset;
                    uint32_t block_bytes_to_write = ((uint32_t)(len - bytes_written) < block_available) ? (uint32_t)(len - bytes_written) : block_available;

                    memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

                    res = vdisk_write(disk, block_ptrs[j], temp_buffer);
                    if (res != 0)
                    {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    bytes_written += block_bytes_to_write;
                    current_offset += block_bytes_to_write;
                }

                if (indirect_buffer_modified)
                {
                    res = vdisk_write(disk, indirect_ptrs[i], indirect_buffer);
                    if (res != 0)
                    {
                        return bytes_written > 0 ? bytes_written : res;
                    }
                }
            }

            if (buffer_modified)
            {
                res = vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                if (res != 0)
                {
                    return bytes_written > 0 ? bytes_written : res;
                }
            }
        }
    }

    if (new_size > original_size)
    {
        inode->size = new_size;
    }

    res = vdisk_write(disk, inode_block, block_buffer);
    if (res != 0)
    {
        return bytes_written > 0 ? bytes_written : res;
    }

    vdisk_sync(disk);
    return bytes_written;
}