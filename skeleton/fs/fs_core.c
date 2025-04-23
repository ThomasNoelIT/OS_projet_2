#include <stdio.h>
#include <string.h>
#include "fs_core.h"
#include "../include/fs.h"
#include "../include/vdisk.h"
#include "fs_utils.h"


static const uint16_t MAGIC_NUMBER[8] = {
  0xf055, 0x4c49, 0x4547, 0x4549, 0x4e46, 0x4f30, 0x3934, 0x300f
};

typedef struct {
  uint16_t magic[8];
  uint32_t num_blocks;
  uint32_t num_inode_blocks;
  uint32_t block_size;
} superblock_t;

typedef struct {
  uint32_t valid;
  uint32_t size;
  uint32_t direct[4];
  uint32_t indirect1;
  uint32_t indirect2;
} inode_t;

int core_format(char *disk_name, int inodes) {
  DISK disk;
  uint8_t block_buffer[BLOCK_SIZE];
  superblock_t sb;
  int res;

  res = vdisk_on(disk_name, &disk);
  if (res != 0) {
    return res;
  }
  uint32_t total_blocks = disk.size_in_sectors;
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_blocks = (inodes + inodes_per_block - 1) / inodes_per_block;

  if (total_blocks < 1 + inode_blocks + 1) {
    vdisk_off(&disk);
    return vdisk_ENOSPACE;
  }

  memset(&sb, 0, sizeof(superblock_t));
  memcpy(sb.magic, MAGIC_NUMBER, 8);
  sb.num_blocks = total_blocks;
  sb.num_inode_blocks = inode_blocks;
  sb.block_size = BLOCK_SIZE;

  clear_block(block_buffer);
  memcpy(block_buffer, &sb, sizeof(superblock_t));

  res = vdisk_write(&disk, 0, block_buffer);
  if (res != 0) {
    vdisk_off(&disk);
    return res;
  }

  clear_block(block_buffer);

  for (uint32_t i = 0; i < inode_blocks; i++) {
    res = vdisk_write(&disk, i + 1, block_buffer);
    if (res != 0) {
      vdisk_off(&disk);
      return res;
    }
  }

  vdisk_sync(&disk);
  vdisk_off(&disk);

  return 0;
}


void fs_core_init(void) {
    printf("fs_core_init appelé\n");
}
