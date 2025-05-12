
#include "../include/fs_core.h"

static superblock_t superblock;
static uint32_t total_inodes = 0;

uint8_t *block_bitmap = NULL;        // bitmap for block allocation
static uint8_t *inode_bitmap = NULL; // bitmap for inode allocation

static bool disk_mounted = false;

uint32_t fs_get_num_blocks()
{
  return superblock.num_blocks;
}

bool fs_is_mounted()
{
  return disk_mounted;
}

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

  if (total_blocks < 1 + inode_blocks + 1)
  {
    vdisk_off(&disk);
    return vdisk_ENOSPACE;
  }

  memset(&sb, 0, sizeof(superblock_t));
  memcpy(sb.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER));
  sb.num_blocks = total_blocks;
  sb.num_inode_blocks = inode_blocks;
  sb.block_size = BLOCK_SIZE;

  printf("Number of inode block: %u\n", sb.num_inode_blocks);

  clear_block(block_buffer);
  memcpy(block_buffer, &sb, sizeof(superblock_t));

  res = vdisk_write(&disk, 0, block_buffer);
  if (res != 0)
  {
    vdisk_off(&disk);
    return res;
  }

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

  vdisk_sync(&disk);
  vdisk_off(&disk);

  return 0;
}

int core_mount(DISK *disk)
{
  if (disk_mounted)
  {
    return ERR_DISK_ALREADY_MOUNTED;
  }
  uint8_t block_buffer[BLOCK_SIZE];
  // Read superblock
  int res = vdisk_read(disk, 0, block_buffer);
  if (res != 0)
  {
    return res;
  }

  // Debug
  printf("Raw superblock bytes:\n");
  for (int i = 0; i < 32; i++)
  {
    printf("%02x ", block_buffer[i]);
    if ((i + 1) % 16 == 0)
      printf("\n");
  }
  printf("\n");

  memcpy(&superblock, block_buffer, sizeof(superblock_t));

  printf("Superblock values:\n");
  printf("Magic: ");
  for (size_t i = 0; i < sizeof(sizeof(MAGIC_NUMBER)); i++)
  {
    printf("%04x ", superblock.magic[i]);
  }
  printf("\nNum_blocks: %u\n", superblock.num_blocks);
  printf("num_inode_blocks: %u\n", superblock.num_inode_blocks);
  printf("block_size: %u\n", superblock.block_size);

  // Verify magic number
  if (memcmp(superblock.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER)) != 0)
  {
    printf("Magic number mismatch!\n");
    return ERR_DISK_FORMAT_ERROR;
  }

  if (superblock.num_blocks > disk->size_in_sectors)
  {
    fprintf(stderr, "Error: Invalid number of blocks in superblock: %u (disk has %u sectors)\n",
            superblock.num_blocks, disk->size_in_sectors);
    return ERR_DISK_FORMAT_ERROR;
  }

  if (superblock.num_inode_blocks > superblock.num_blocks)
  {
    fprintf(stderr, "Error: Invalid number of inode blocks: %u (total blocks: %u)\n",
            superblock.num_inode_blocks, superblock.num_blocks);
    return ERR_DISK_FORMAT_ERROR;
  }
  /*
  // Debug Read the first inode
  res = vdisk_read(disk, 1, block_buffer);
  if (res != 0) {
    return res;
  }

  // Debug
  printf("Raw first inode block (first 64 bytes):\n");
  for (int i = 0; i < 64; i++) {
    printf("%02x ", block_buffer[i]);
    if ((i+1) % 16 == 0) printf("\n");
  }
  printf("\n");

  //Debug
  printf("First inode interpreted manually:\n");
  uint32_t *ptr = (uint32_t *)block_buffer;
  printf("valid: %u\n", ptr[0]);
  printf("size: %u\n", ptr[1]);
  printf("direct[0]: %u\n", ptr[2]);
  printf("direct[1]: %u\n", ptr[3]);
  printf("direct[2]: %u\n", ptr[4]);
  printf("direct[3]: %u\n", ptr[5]);
  printf("indirect1: %u\n", ptr[6]);
  printf("indirect2: %u\n", ptr[7]);
  */
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  total_inodes = superblock.num_inode_blocks * inodes_per_block;
  // Init the block bitmap
  uint32_t total_blocks = superblock.num_blocks;
  uint32_t bitmap_size = (total_blocks + 7) / 8;

  block_bitmap = calloc(bitmap_size, 1);
  if (block_bitmap == NULL)
  {
    return ERR_MEMORY_ALLOCATION;
  }

  // Init the inode bitmap
  uint32_t inode_bitmap_size = (total_inodes + 7) / 8;
  inode_bitmap = calloc(inode_bitmap_size, 1);
  if (inode_bitmap == NULL)
  {
    free(block_bitmap);
    block_bitmap = NULL;
    return ERR_MEMORY_ALLOCATION;
  }

  // Set the superblock occupied
  set_bitmap(block_bitmap, 0);

  for (uint32_t i = 1; i <= superblock.num_inode_blocks; i++)
  {
    if (i >= superblock.num_blocks)
    {
      fprintf(stderr, "Warning: Attempting to mark block %u as used, but only %u blocks exist\n",
              i, superblock.num_blocks);
      continue;
    }
    set_bitmap(block_bitmap, i);
  }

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
      // printf("Inode %d: valid=%d, size=%d, direct=[%d,%d,%d,%d], indirect=[%d,%d]\n",inode_num, inodes[j].valid, inodes[j].size,inodes[j].direct[0], inodes[j].direct[1], inodes[j].direct[2], inodes[j].direct[3],inodes[j].indirect1, inodes[j].indirect2);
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

int core_create(DISK *disk)
{
  if (!disk_mounted)
  {
    // printf("Disk not mounted, mounting...\n");
    // core_mount(disk);
    // if (!disk_mounted)
    // {
    return ERR_NO_DISK_MOUNTED;
    // }
  }
  int fa_inode = find_free_bitmap(inode_bitmap, total_inodes);
  // printf("Free inode: %d\n", fa_inode);
  // printf("Inode bitmap:\n");
  // for (int i = 0; i < total_inodes / 8; i++)
  // {
  //   printf("%02x ", inode_bitmap[i]);
  //   if ((i + 1) % 16 == 0)
  //     printf("\n");
  // }
  // printf("\n");
  // printf("Block bitmap:\n");
  // for (int i = 0; i < superblock.num_blocks / 8; i++)
  // {
  //   printf("%02x ", block_bitmap[i]);
  //   if ((i + 1) % 16 == 0)
  //     printf("\n");
  // }
  // printf("\n");
  // printf("Free inode: %d\n", fa_inode);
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
  // printf("Read inode block %d\n", inode_block);
  if (res != 0)
  {
    return res;
  }

  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
  if (inode.valid == 1)
  {
    return ERR_INODE_IN_USE;
  }

  // Initialize the inode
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
  // printf("Inode %d created\n", fa_inode);
  if (res != 0)
  {
    clear_bitmap(inode_bitmap, fa_inode);
    return res;
  }
  vdisk_sync(disk);

  return fa_inode;
}

int core_delete(DISK *disk, int inode_num)
{
  return fs_core_delete(disk, inode_num, total_inodes, inode_bitmap);
}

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
  // Debug
  // printf("Inode number: %d\n", inode_num);
  // printf("valid: %u\n", inode.valid);
  // printf("size: %u\n", inode.size);
  // printf("direct[0]: %u\n", inode.direct[0]);
  // printf("direct[1]: %u\n", inode.direct[1]);
  // printf("direct[2]: %u\n", inode.direct[2]);
  // printf("direct[3]: %u\n", inode.direct[3]);
  // printf("indirect1: %u\n", inode.indirect1);
  // printf("indirect2: %u\n", inode.indirect2);

  if (inode.valid == 1)
  {
    return inode.size;
  }
  return ERR_INODE_NOT_FOUND;
}

int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset)
{
  return fs_core_read(disk, inode_num, data, len, offset, total_inodes, inode_bitmap);
}

int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset)
{
  return fs_core_write(disk, inode_num, data, len, offset, total_inodes, inode_bitmap);
}

void fs_core_init(void)
{
  printf("fs_core_init appelé\n");
}
