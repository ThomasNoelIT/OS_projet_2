#ifndef FS_CORE_H
#define FS_CORE_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "vdisk.h"
#include "fs_core_read.h"
#include "fs_core_write.h"
#include "error.h"
#include "fs_utils.h"
#include "fs_core_delete.h"

typedef struct
{
    uint16_t magic[8];
    uint32_t num_blocks;
    uint32_t num_inode_blocks;
    uint32_t block_size;
} superblock_t;

typedef struct
{
    uint32_t valid;
    uint32_t size;
    uint32_t direct[4];
    uint32_t indirect1;
    uint32_t indirect2;
} inode_t;

#define INODES_PER_BLOCK (BLOCK_SIZE / sizeof(inode_t))

static const uint16_t MAGIC_NUMBER[8] = {
    0x55f0, 0x494c, 0x4745, 0x4945, 0x464e, 0x304f, 0x3439, 0x0f30
    // 0xf055, 0x4c49, 0x4547, 0x4549, 0x4e46, 0x4f30, 0x3934, 0x300f
};
extern uint8_t *block_bitmap;
extern uint8_t *inode_bitmap;

uint32_t fs_get_num_blocks();

bool fs_is_mounted(void);

uint32_t get_inode_block(int inode_num);

uint32_t get_inode_offset(int inode_num);

int core_format(const char *disk_name, int inodes);

int core_mount(DISK *disk);

int core_unmount();

int core_create(DISK *disk);

int core_delete(DISK *disk, int inode_num);

int core_stat(DISK *disk, int inode_num);

int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset);

int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset);

#endif
