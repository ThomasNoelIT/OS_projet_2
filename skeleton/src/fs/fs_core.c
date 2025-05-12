/*
 * fs_core.c - Core implementation of the Simple and Safe File System (SSFS)
 *
 * This file contains the core functionality of the SSFS file system,
 * including disk formatting, mounting, unmounting, and inode management.
 * It implements the backend for the public API defined in fs.h.
 */
#include "../include/fs_core.h"

static superblock_t superblock;
static uint32_t total_inodes = 0;

/* Allocation bitmpa */
uint8_t *block_bitmap = NULL; 
uint8_t *inode_bitmap = NULL;

static bool disk_mounted = false;

/*
 * fs_get_num_blocks - Get the total of blocks in the mounted filesystem
 *
 * Return: the total of blocks in the mounted filesystem
 */
uint32_t fs_get_num_blocks()
{
  return superblock.num_blocks;
}

/*
 * fs_is_mounted - Check if a filesystem is currently mounted
 *
 * Return: true if a filesystem is mounted, false otherwise
 */
bool fs_is_mounted()
{
  return disk_mounted;
}

/**
 * core_format - Format a disk with the SSFS filesystem
 * @disk_name: Name of the disk image file to format
 * @inodes: Number of inodes to allocate (minimum 1)
 * 
 * Creates a nex SSFS filesystem on the specified disk. This involves:
 * 1. Writting the superblock with the appropriate magic number
 * 2. Allocating and initializing the inode blocks
 * 3. Setting up the initial filesystem structure
 * 
 * Return: 0 on success, negative error code on failure
 */
int core_format(const char *disk_name, int inodes)
{
  DISK disk;
  uint8_t block_buffer[BLOCK_SIZE];
  superblock_t sb;
  int res;

  res = vdisk_on(disk_name, &disk);
  if (res != 0)
  {
    return res;
  }
  uint32_t total_blocks = disk.size_in_sectors;
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_blocks = (inodes + inodes_per_block - 1) / inodes_per_block;

  /* Check the disk is large enought to hold the filesystem structure */
  if (total_blocks < 1 + inode_blocks + 1) /* 1 superblock + inode blocks + at least 1 data block */
  {
    vdisk_off(&disk);
    return vdisk_ENOSPACE;
  }

  /* Initialize the superblock */
  memset(&sb, 0, sizeof(superblock_t));
  memcpy(sb.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER));
  sb.num_blocks = total_blocks;
  sb.num_inode_blocks = inode_blocks;
  sb.block_size = BLOCK_SIZE;

  /* Write the superblock to disk at block 0*/
  clear_block(block_buffer);
  memcpy(block_buffer, &sb, sizeof(superblock_t));

  res = vdisk_write(&disk, 0, block_buffer);
  if (res != 0)
  {
    vdisk_off(&disk);
    return res;
  }

  /* Initialize inode block (all filed with 0) */
  clear_block(block_buffer);
  for (uint32_t i = 0; i < inode_blocks; i++)
  {
    res = vdisk_write(&disk, i + 1, block_buffer);
    if (res != 0)
    {
      vdisk_off(&disk);
      return res;
    }
  }

  /* Flush changes to disk and close */
  vdisk_sync(&disk);
  vdisk_off(&disk);

  return 0;
}

/**
 * core_mount - Mount an SSFS filesystem
 * @disk: Pointer to the opened disk to mount
 * 
 * Mounts an existing SSFS filesystem by:
 * 1. Reading and validating the superblock (magic number)
 * 2. Setting up the block and inode bitmaps
 * 3. Scanning existing inodes and blocks to populate bitmaps
 * 
 * Return 0 on succes, negative error code on failure
 */
int core_mount(DISK *disk)
{
  if (disk_mounted)
  {
    return ERR_DISK_ALREADY_MOUNTED;
  }
  uint8_t block_buffer[BLOCK_SIZE];
  
  /* Read superblock */
  int res = vdisk_read(disk, 0, block_buffer);
  if (res != 0)
  {
    return res;
  }

  memcpy(&superblock, block_buffer, sizeof(superblock_t));

  if (memcmp(superblock.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER)) != 0)
  {
    return ERR_DISK_FORMAT_ERROR;
  }
  
  if (superblock.num_blocks > disk->size_in_sectors)
  {
    return ERR_DISK_FORMAT_ERROR;
  }

  if (superblock.num_inode_blocks > superblock.num_blocks)
  {
    return ERR_DISK_FORMAT_ERROR;
  }

  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  total_inodes = superblock.num_inode_blocks * inodes_per_block;
  
  /* Initialize the block bitmap */ 
  uint32_t total_blocks = superblock.num_blocks;
  uint32_t bitmap_size = (total_blocks + 7) / 8; /* +7 to round up to nearest byte */

  block_bitmap = calloc(bitmap_size, 1);
  if (block_bitmap == NULL)
  {
    return ERR_MEMORY_ALLOCATION;
  }

  /* Initialize the inode bitmap */ 
  uint32_t inode_bitmap_size = (total_inodes + 7) / 8;
  inode_bitmap = calloc(inode_bitmap_size, 1);
  if (inode_bitmap == NULL)
  {
    free(block_bitmap);
    block_bitmap = NULL;
    return ERR_MEMORY_ALLOCATION;
  }

  set_bitmap(block_bitmap, 0);

  for (uint32_t i = 1; i <= superblock.num_inode_blocks; i++)
  {
    if (i >= superblock.num_blocks)
    {
      continue;
    }
    set_bitmap(block_bitmap, i);
  }

  /* Scan process */
  uint8_t indirect_buffer[BLOCK_SIZE];
  uint8_t doubly_indirect_buffer[BLOCK_SIZE];

  for (uint32_t i = 0; i < superblock.num_inode_blocks; i++)
  {
    res = vdisk_read(disk, i + 1, block_buffer);
    if (res != 0)
    {
      free(block_bitmap);
      free(inode_bitmap);
      block_bitmap = NULL;
      inode_bitmap = NULL;
      return res;
    }

    inode_t *inodes = (inode_t *)block_buffer;
    for (uint32_t j = 0; j < inodes_per_block; j++)
    {
      uint32_t inode_num = i * inodes_per_block + j;
      if (inode_num >= total_inodes || inodes[j].valid == 0)
      {
        continue;
      }
      set_bitmap(inode_bitmap, inode_num);

      for (int k = 0; k < 4; k++)
      {
        if (inodes[j].direct[k] != 0)
        {
          set_bitmap(block_bitmap, inodes[j].direct[k]);
        }
      }

      if (inodes[j].indirect1 != 0)
      {
        set_bitmap(block_bitmap, inodes[j].indirect1);

        res = vdisk_read(disk, inodes[j].indirect1, indirect_buffer);
        if (res != 0)
        {
          continue;
        }

        uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
        for (uint32_t k = 0; k < BLOCK_SIZE / sizeof(uint32_t); k++)
        {
          if (block_ptrs[k] != 0)
          {
            set_bitmap(block_bitmap, block_ptrs[k]);
          }
        }
      }
      if (inodes[j].indirect2 != 0)
      {
        set_bitmap(block_bitmap, inodes[j].indirect2);

        res = vdisk_read(disk, inodes[j].indirect2, doubly_indirect_buffer);
        if (res != 0)
        {
          continue;
        }

        uint32_t *indirect_ptrs = (uint32_t *)doubly_indirect_buffer;
        for (uint32_t k = 0; k < BLOCK_SIZE / sizeof(uint32_t); k++)
        {
          if (indirect_ptrs[k] != 0)
          {
            set_bitmap(block_bitmap, indirect_ptrs[k]);

            res = vdisk_read(disk, indirect_ptrs[k], indirect_buffer);
            if (res == 0)
            {
              uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
              for (uint32_t l = 0; l < BLOCK_SIZE / sizeof(uint32_t); l++)
              {
                if (block_ptrs[l] != 0)
                {
                  set_bitmap(block_bitmap, block_ptrs[l]);
                }
              }
            }
          }
        }
      }
    }
  }
  disk_mounted = true;
  return 0;
}

/**
 * core_unmount - Unmount an SSFS filesystem
 * @disk: Pointer to the mounted disk to unmount
 * 
 * Unmounts an existing filesystem by: 
 * 1. Liberate the bitmaps
 * 2. CHange the flag to indicate no disk is currently mounted
 * 
 * Return 0 on success, negative error code on failure
 */
int core_unmount()
{
  if (block_bitmap != NULL)
  {
    free(block_bitmap);
    block_bitmap = NULL;
  }
  if (inode_bitmap != NULL)
  {
    free(inode_bitmap);
    inode_bitmap = NULL;
  }
  disk_mounted = false;
  return 0;
}

/**
 * core_create - Creates a file on the filesystem
 * @disk: Pointer to the mounted disk
 * 
 * Creates a file by: 
 * 1. Validate the disk is mounted
 * 2. Get the first inode available
 * 3. Initialize the target inode
 * 4. Write the inode on disk
 * 5. Mark the target inode as used
 * 
 * Return 0 on succes, negative error code on failure
 */
int core_create(DISK *disk)
{
  if (!disk_mounted)
  {
    return ERR_NO_DISK_MOUNTED;
  }
  int fa_inode = find_free_bitmap(inode_bitmap, total_inodes);
  if (fa_inode < 0)
  {
    return fa_inode;
  }
  uint8_t block_buffer[BLOCK_SIZE];
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_block = 1 + (fa_inode / inodes_per_block);
  uint32_t inode_offset = (fa_inode % inodes_per_block) * sizeof(inode_t);

  inode_t inode;
  int res = vdisk_read(disk, inode_block, block_buffer);
  if (res != 0)
  {
    return res;
  }

  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
  if (inode.valid == 1)
  {
    return ERR_INODE_IN_USE;
  }

  inode.valid = 1;
  inode.size = 0;
  for (int i = 0; i < 4; i++)
  {
    inode.direct[i] = 0;
  }
  inode.indirect1 = 0;
  inode.indirect2 = 0;

  set_bitmap(inode_bitmap, fa_inode);
  memcpy(block_buffer + inode_offset, &inode, sizeof(inode_t));
  
  res = vdisk_write(disk, inode_block, block_buffer);
  if (res != 0)
  {
    clear_bitmap(inode_bitmap, fa_inode);
    return res;
  }

  vdisk_sync(disk);
  return fa_inode;
}

/**
 * core_delete - Deletes a file from the filesystem
 * @disk: Pointer to the mounted disk
 * @inode_num: Number of the inode to delete
 * 
 * Delegates to fs_core_delete for the actual implementation.
 * See fs_core_delete.c for detailed documentation
 * 
 * Return 0 on success, negative error code on failure
 */
int core_delete(DISK *disk, int inode_num)
{
  return fs_core_delete(disk, inode_num, total_inodes, inode_bitmap);
}

/**
 * core_stat - Get the file size
 * @disk: Pointer to the mounted disk
 * @inode_num: Number of the inode to get the size of
 * 
 * Return the file size on succes, negative error code on failure
 */
int core_stat(DISK *disk, int inode_num)
{
  uint8_t block_buffer[BLOCK_SIZE];
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_block = 1 + (inode_num / inodes_per_block);
  uint32_t inode_offset = (inode_num % inodes_per_block) * sizeof(inode_t);

  inode_t inode;
  int res = vdisk_read(disk, inode_block, block_buffer);
  if (res != 0)
  {
    return res;
  }

  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));

  if (inode.valid == 1)
  {
    return inode.size;
  }
  return ERR_INODE_NOT_FOUND;
}

/**
 * core_read - Reads data from a file
 * @disk: Pointer to the mounted disk
 * @inode_num: Number of the inode to read from
 * @data: Buffer to store the read data
 * @len: Number of bytes to read
 * @offset: Offset in the file to start reading from
 *
 * Delegates to fs_core_read for the actual implementation.
 * See fs_core_read.c for detailed documentation.
 *
 * Return: Number of bytes read on success, negative error code on failure
 */
int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset)
{
  return fs_core_read(disk, inode_num, data, len, offset, total_inodes, inode_bitmap);
}

/**
 * core_write - Writes data to a file
 * @disk: Pointer to the mounted disk
 * @inode_num: Number of the inode to write to
 * @data: Buffer containing the data to write
 * @len: Number of bytes to write
 * @offset: Offset in the file to start writing at
 *
 * Delegates to fs_core_write for the actual implementation.
 * See fs_core_write.c for detailed documentation.
 *
 * Return: Number of bytes written on success, negative error code on failure
 */
int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset)
{
  return fs_core_write(disk, inode_num, data, len, offset, total_inodes, inode_bitmap);
}

