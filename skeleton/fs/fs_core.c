#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fs_core.h"
#include "../include/fs.h"
#include "../include/vdisk.h"
#include "../include/error.h"
#include "fs_utils.h"


static uint8_t *block_bitmap = NULL;  //bitmap for block allocation
static uint8_t *inode_bitmap = NULL;  //bitmap for inode allocation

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

static superblock_t superblock;
static uint32_t total_inodes = 0;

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

int core_mount(DISK *disk) {
  uint8_t block_buffer[BLOCK_SIZE];
  // Read superblock
  vdisk_read(disk, 0, block_buffer);
  memcpy(&superblock, block_buffer, sizeof(superblock_t));
  // Verify magic number
  if (memcmp(superblock.magic, MAGIC_NUMBER, 8) != 0) {
    return ERR_DISK_FORMAT_ERROR;
  }

  // Init the bitmap
  uint32_t total_blocks = superblock.num_blocks;
  uint32_t bitmap_size = (total_blocks) + 7 / 8;

  block_bitmap = calloc(bitmap_size, 1);

  if (block_bitmap == NULL) {
    return ERR_MEMORY_ALLOCATION;
  }

  // Set the superblock occupied
  set_bitmap(block_bitmap, 0);
  for (uint32_t i = 1; i <= superblock.num_inode_blocks; i++) {
    set_bitmap(block_bitmap, i);
  }

  return 0;
}

int core_unmount() {
  if (block_bitmap != NULL) {
    free(block_bitmap);
    block_bitmap = NULL;
  }
  if (inode_bitmap != NULL) {
    free(inode_bitmap);
    inode_bitmap = NULL;
  }
  return 0;
}

int core_create(DISK *disk) {
  
  return 0;
}

int core_delete(DISK *disk, int inode_num) {

  return 0;
}

int core_stat(DISK *disk, int inode_num) {

  return 0;
}

int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset) {
  
  return 0;
}


int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset) {

  return 0;
}

void fs_core_init(void) {
    printf("fs_core_init appelé\n");
}
