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
  0x55f0, 0x494c, 0x4745, 0x4945, 0x464e, 0x304f, 0x3439, 0x0f30
  //0xf055, 0x4c49, 0x4547, 0x4549, 0x4e46, 0x4f30, 0x3934, 0x300f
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
  memcpy(sb.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER));
  sb.num_blocks = total_blocks;
  sb.num_inode_blocks = inode_blocks;
  sb.block_size = BLOCK_SIZE;
  
  printf("Number of inode block: %u\n", sb.num_inode_blocks);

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
  int res = vdisk_read(disk, 0, block_buffer);
  if (res != 0) {
    return res;
  }

  // Debug
  printf("Raw superblock bytes:\n");
  for (int i = 0; i < 32; i++) {
    printf("%02x ", block_buffer[i]);
    if((i+1) % 16 == 0) printf("\n");
  }
  printf("\n");

  memcpy(&superblock, block_buffer, sizeof(superblock_t));
  
  printf("Superblock values:\n");
  printf("Magic: ");
  for (int i = 0; i < sizeof(sizeof(MAGIC_NUMBER)); i++) {
    printf("%04x ", superblock.magic[i]);
  }
  printf("\nNum_blocks: %u\n", superblock.num_blocks);
  printf("num_inode_blocks: %u\n", superblock.num_inode_blocks);
  printf("block_size: %u\n", superblock.block_size);


  // Verify magic number
  if (memcmp(superblock.magic, MAGIC_NUMBER, sizeof(MAGIC_NUMBER)) != 0) {
    printf("Magic number mismatch!\n");
    return ERR_DISK_FORMAT_ERROR;
  }
  
  if (superblock.num_blocks > disk->size_in_sectors) {
    fprintf(stderr, "Error: Invalid number of blocks in superblock: %u (disk has %u sectors)\n", 
            superblock.num_blocks, disk->size_in_sectors);
    return ERR_DISK_FORMAT_ERROR;
  }

  if (superblock.num_inode_blocks > superblock.num_blocks) {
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
  if (block_bitmap == NULL) {
    return ERR_MEMORY_ALLOCATION;
  }

  // Init the inode bitmap
  uint32_t inode_bitmap_size = (total_inodes + 7) / 8;
  inode_bitmap = calloc(inode_bitmap_size, 1);
  if (inode_bitmap == NULL) {
    free(block_bitmap);
    block_bitmap = NULL;
    return ERR_MEMORY_ALLOCATION;
  }

  // Set the superblock occupied
  set_bitmap(block_bitmap, 0);

  for (uint32_t i = 1; i <= superblock.num_inode_blocks; i++) {
    if (i >= superblock.num_blocks) {
      fprintf(stderr, "Warning: Attempting to mark block %u as used, but only %u blocks exist\n",
            i, superblock.num_blocks);
      continue;
    }
    set_bitmap(block_bitmap, i);
  }
  
  uint8_t indirect_buffer[BLOCK_SIZE];
  uint8_t doubly_indirect_buffer[BLOCK_SIZE];

  for (uint32_t i = 0; i < superblock.num_inode_blocks; i++) {
    res = vdisk_read(disk, i + 1, block_buffer);
    if (res != 0) {
      free(block_bitmap);
      free(inode_bitmap);
      block_bitmap = NULL;
      inode_bitmap = NULL;
      return res;
    }

    inode_t *inodes = (inode_t *)block_buffer;
    for (uint32_t j = 0; j < inodes_per_block; j++) {
      uint32_t inode_num = i * inodes_per_block + j;
      // printf("Inode %d: valid=%d, size=%d, direct=[%d,%d,%d,%d], indirect=[%d,%d]\n",inode_num, inodes[j].valid, inodes[j].size,inodes[j].direct[0], inodes[j].direct[1], inodes[j].direct[2], inodes[j].direct[3],inodes[j].indirect1, inodes[j].indirect2);
      if (inode_num >= total_inodes || inodes[j].valid == 0) {
        continue;
      }
      set_bitmap(inode_bitmap, inode_num);

      for (int k = 0; k < 4; k++) {
        if (inodes[j].direct[k] != 0) {
          set_bitmap(block_bitmap, inodes[j].direct[k]);
        }
      }

      if (inodes[j].indirect1 != 0) {
        set_bitmap(block_bitmap, inodes[j].indirect1);

        res = vdisk_read(disk, inodes[j].indirect1, indirect_buffer);
        if (res != 0) {
          continue;
        }

        uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
        for (uint32_t k = 0; k < BLOCK_SIZE / sizeof(uint32_t); k++) {
          if (block_ptrs[k] != 0) {
            set_bitmap(block_bitmap, block_ptrs[k]);
          }
        }
      }
      if (inodes[j].indirect2 != 0) {
        set_bitmap(block_bitmap, inodes[j].indirect2);

        res = vdisk_read(disk, inodes[j].indirect2, doubly_indirect_buffer);
        if (res != 0) {
          continue;
        }

        uint32_t * indirect_ptrs = (uint32_t *)doubly_indirect_buffer;
        for (uint32_t k = 0; k < BLOCK_SIZE / sizeof(uint32_t); k++) {
          if (indirect_ptrs[k] != 0) {
            set_bitmap(block_bitmap, indirect_ptrs[k]);

            res = vdisk_read(disk, indirect_ptrs[k], indirect_buffer);
            if (res == 0) {
              uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
              for (uint32_t l = 0; l < BLOCK_SIZE / sizeof(uint32_t); l++) {
                if (block_ptrs[l] != 0) {
                  set_bitmap(block_bitmap, block_ptrs[l]);
                }
              }
            }
          }
        }
      }
    }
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
  int fa_inode = find_free_bitmap(inode_bitmap, total_inodes);
  if (fa_inode < 0) {
    return fa_inode;
  }
  uint8_t block_buffer[BLOCK_SIZE];
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_block = 1 + (fa_inode / inodes_per_block);
  uint32_t inode_offset = (fa_inode % inodes_per_block) * sizeof(inode_t);

  inode_t inode;
  int res = vdisk_read(disk, inode_block, block_buffer);
  if (res != 0) {
    return res;
  }
  // Verify if the inode is indeed available
  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
  if (inode.valid == 1) {
    return ERR_INODE_IN_USE;
  }
  // Initialize the inode
  inode.valid = 1;
  inode.size = 0;
  for (int i = 0; i < 4; i++) {
    inode.direct[i] = 0;
  }
  inode.indirect1 = 0;
  inode.indirect2 = 0;
  set_bitmap(inode_bitmap, fa_inode);
  memcpy(block_buffer + inode_offset, &inode, sizeof(inode_t));
  res = vdisk_write(disk, inode_block, block_buffer);
  if (res != 0) {
    clear_bitmap(inode_bitmap, fa_inode);
    return res;
  }
  vdisk_sync(disk);
  return fa_inode;
}

int core_delete(DISK *disk, int inode_num) {
  uint8_t block_buffer[BLOCK_SIZE];
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_block = 1 + (inode_num / inodes_per_block);
  uint32_t inode_offset = (inode_num % inodes_per_block) * sizeof(inode_t);
  
  uint32_t total_blocks = superblock.num_blocks;
  uint32_t block_bitmap_size = (total_blocks + 7) / 8;
  uint32_t inode_bitmap_size = (total_inodes + 7) / 8;

  uint8_t *local_block_bitmap = malloc(block_bitmap_size);
  uint8_t *local_inode_bitmap = malloc(inode_bitmap_size);

  if (local_block_bitmap == NULL || local_inode_bitmap == NULL) {
    if (local_block_bitmap) {
      free(local_block_bitmap);
    }
    if (local_inode_bitmap) {
      free(local_inode_bitmap);
    }
    return ERR_MEMORY_ALLOCATION;
  }

  memcpy(local_block_bitmap, block_bitmap, block_bitmap_size);
  memcpy(local_inode_bitmap, inode_bitmap, inode_bitmap_size);

  int res = vdisk_read(disk, inode_block, block_buffer);
  if (res != 0) {
    return res;
  }
  inode_t inode;
  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
  if (inode.valid != 1) {
    return ERR_INODE_NOT_IN_USE; 
  }
  
  for (int i = 0; i < 4; i++) {
    if (inode.direct[i] != 0) {
      clear_bitmap(local_block_bitmap, inode.direct[i]);
    }
  }
  uint8_t indirect_buffer[BLOCK_SIZE];
  if (inode.indirect1 != 0) {
    clear_bitmap(local_block_bitmap, inode.indirect1);

    res = vdisk_read(disk, inode.indirect1, indirect_buffer);
    
    uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
    for (uint32_t i = 0; i < BLOCK_SIZE / sizeof(uint32_t); i++) {
      if (block_ptrs[i] != 0) {
        clear_bitmap(local_block_bitmap, block_ptrs[i]);
      }
    }
  }
  if (inode.indirect2 != 0) {
    clear_bitmap(local_block_bitmap, inode.indirect2);

    res = vdisk_read(disk, inode.indirect2, indirect_buffer);

    uint32_t *indirect_ptrs = (uint32_t *)indirect_buffer;
    for (uint32_t i = 0; i < BLOCK_SIZE / sizeof(uint32_t); i++) {   
      if (indirect_ptrs[i] != 0) {
        clear_bitmap(local_block_bitmap, indirect_ptrs[i]);
        res = vdisk_read(disk, indirect_ptrs[i], indirect_buffer);
        if (res == 0) {
          uint32_t *block_ptrs = (uint32_t *)indirect_ptrs;
          for (uint32_t j = 0;j < BLOCK_SIZE / sizeof(uint32_t); j++) {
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
  if (res != 0) {
    return res;
  }
  memcpy(block_bitmap, local_block_bitmap, block_bitmap_size);
  memcpy(inode_bitmap, local_inode_bitmap, inode_bitmap_size);
  free(local_block_bitmap);
  free(local_inode_bitmap);
  vdisk_sync(disk);

  return 0;
}

int core_stat(DISK *disk, int inode_num) { 
  uint8_t block_buffer[BLOCK_SIZE];
  uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
  uint32_t inode_block = 1 + (inode_num / inodes_per_block);
  uint32_t inode_offset = (inode_num % inodes_per_block) * sizeof(inode_t);

  inode_t inode;
  int res = vdisk_read(disk, inode_block, block_buffer);
  if (res != 0) {
    return res;
  }

  memcpy(&inode, block_buffer + inode_offset, sizeof(inode_t));
  // Debug
  printf("Inode number: %d\n", inode_num);
  printf("valid: %u\n", inode.valid);
  printf("size: %u\n", inode.size);
  printf("direct[0]: %u\n", inode.direct[0]);
  printf("direct[1]: %u\n", inode.direct[1]);
  printf("direct[2]: %u\n", inode.direct[2]);
  printf("direct[3]: %u\n", inode.direct[3]);
  printf("indirect1: %u\n", inode.indirect1);
  printf("indirect2: %u\n", inode.indirect2);

  if (inode.valid == 1) {
    return inode.size;
  }
  return ERR_INODE_NOT_FOUND;
}


int read_from_indirect_block(DISK *disk, uint32_t indirect_block_num, 
                            uint8_t *data, int bytes_to_read, int *bytes_read, 
                            int *current_offset, uint32_t start_logical_block) {

    printf("DEBUG: Reading from indirect block %u\n", indirect_block_num);
    printf("DEBUG: Current offset: %d, bytes_read: %d, bytes_to_read: %d\n", *current_offset, *bytes_read, bytes_to_read);
    printf("DEBUG: Start logical block: %u\n", start_logical_block);
    uint8_t indirect_buffer[BLOCK_SIZE];
    uint8_t temp_buffer[BLOCK_SIZE];
    int res;
    
    res = vdisk_read(disk, indirect_block_num, indirect_buffer);
    if (res != 0) {
        return res;
    }
    
    uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
    printf("DEBUG: First 8 pointers in indirect block: \n");
    for (int i = 0; i < 8 && i < BLOCK_SIZE / sizeof(uint32_t); i++) {
        printf("%u ", block_ptrs[i]);
    }
    printf("\n");
    
    for (uint32_t i = 0; i < BLOCK_SIZE / sizeof(uint32_t) && *bytes_read < bytes_to_read; i++) {
        if (block_ptrs[i] == 0) {
            continue;
        }
        
        uint32_t logical_block = start_logical_block + i;

        if ((*current_offset / BLOCK_SIZE) > logical_block) {
            continue;
        }

        uint32_t block_offset = 0;
        if (logical_block == *current_offset / BLOCK_SIZE) {
            block_offset = *current_offset % BLOCK_SIZE;
        }

        uint32_t block_available = BLOCK_SIZE - block_offset;

        res = vdisk_read(disk, block_ptrs[i], temp_buffer);
        if (res != 0) {
            return res;
        }

        int block_bytes_to_read = ((bytes_to_read - *bytes_read) < block_available) ? (bytes_to_read - *bytes_read) : block_available;

        memcpy(data + *bytes_read, temp_buffer + block_offset, block_bytes_to_read);
        *bytes_read += block_bytes_to_read;
        *current_offset += block_bytes_to_read;
        
    }
    printf("DEBUG: Read %d bytes from indirect block\n", *bytes_read);
    return 0;
}

int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset) {
    if (inode_num < 0 || inode_num >= total_inodes) {
        return ERR_INODE_NOT_FOUND;
    }
    
    if (!get_bitmap(inode_bitmap, inode_num)) {
        return ERR_INODE_NOT_FOUND;
    }
    
    uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
    uint32_t inode_block = 1 + (inode_num / inodes_per_block);
    uint32_t inode_offset = inode_num % inodes_per_block;
    
    uint8_t block_buffer[BLOCK_SIZE];
    int res = vdisk_read(disk, inode_block, block_buffer);
    if (res != 0) {
        return res;
    }
    
    inode_t *inode = (inode_t *)(block_buffer + (inode_offset * sizeof(inode_t)));
    
    if (offset >= inode->size) {
        return 0;  // Nothing to read
    }
    int bytes_to_read = len;
    if (offset + bytes_to_read > inode->size) {
        bytes_to_read = inode->size - offset;
    }
    
    int bytes_read = 0;
    int current_offset = offset;
    uint8_t temp_buffer[BLOCK_SIZE];
    
    for (int i = 0; i < 4 && bytes_read < bytes_to_read; i++) {
        if (inode->direct[i] == 0) {
            continue;
        }
        
        uint32_t block_offset = current_offset % BLOCK_SIZE;
        uint32_t block_available = BLOCK_SIZE - block_offset;
        
        if (current_offset / BLOCK_SIZE > i) {
            continue;
        }
        
        res = vdisk_read(disk, inode->direct[i], temp_buffer);
        if (res != 0) {
            return bytes_read > 0 ? bytes_read : res;
        }
        
        int block_bytes_to_read = (bytes_to_read - bytes_read < block_available) ? 
                                  (bytes_to_read - bytes_read) : block_available;
        
        memcpy(data + bytes_read, temp_buffer + block_offset, block_bytes_to_read);
        bytes_read += block_bytes_to_read;
        current_offset += block_bytes_to_read;
    }
    
    // If we need to read from the indirect1 pointer
    if (bytes_read < bytes_to_read && inode->indirect1 != 0) {
        printf("DEBUG: Using inidrect1 pointer: %u\n", inode->indirect1);
        uint32_t indirect_start_block = 4; // After the 4 direct blocks
        res = read_from_indirect_block(disk, inode->indirect1, 
                                      data + bytes_read, bytes_to_read - bytes_read, 
                                      &bytes_read, &current_offset, indirect_start_block);
        printf("DEBUG: After indirect1, bytes_read: %d\n", bytes_read);
        if (res != 0 && bytes_read == 0) {
            return res;
        }
    }
    
    if (bytes_read < bytes_to_read && inode->indirect2 != 0) { 
        printf("DEBUG: Using indirect2 pointer: %u\n", inode->indirect2); 
        uint8_t doubly_indirect_buffer[BLOCK_SIZE];
        res = vdisk_read(disk, inode->indirect2, doubly_indirect_buffer);
        if (res != 0) {
            return bytes_read > 0 ? bytes_read : res;
        }
        
        uint32_t *indirect_ptrs = (uint32_t *)doubly_indirect_buffer;
        uint32_t ptrs_per_block = BLOCK_SIZE / sizeof(uint32_t);
        uint32_t indirect2_start_block = 4 + ptrs_per_block;

        printf("DEBUG: Indirect2 block contains pointers: ");
        for (int i = 0; i < 8; i++) {
            printf("%u ", indirect_ptrs[i]);
        }
        printf("... (total: %u pointers)\n", ptrs_per_block);

        for (uint32_t i = 0; i < ptrs_per_block && bytes_read < bytes_to_read; i++) {
            if (indirect_ptrs[i] == 0) { continue ;}
            
            uint32_t start_logical_block = indirect2_start_block + i * ptrs_per_block;
            uint32_t current_logical_block = current_offset / BLOCK_SIZE;

            if (start_logical_block + ptrs_per_block <= current_logical_block) {continue;}
            printf("DEBUG: Reading from indirect block %u\n", indirect_ptrs[i]);
            printf("DEBUG: Current offset: %d, bytes_read: %d, bytes_to_read: %d\n", current_offset, bytes_read, bytes_to_read - bytes_read);
            printf("DEBUG: Start logical block: %u\n", start_logical_block);
        



        }

    

    }
    
    return bytes_read;
}


int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset) {
    if (inode_num < 0 || inode_num >= total_inodes) {
        return ERR_INODE_NOT_FOUND;
    }

    if (!get_bitmap(inode_bitmap, inode_num)) {
        return ERR_INODE_NOT_FOUND;
    }

    uint32_t inodes_per_block = BLOCK_SIZE / sizeof(inode_t);
    uint32_t inode_block = 1 + (inode_num / inodes_per_block);
    uint32_t inode_offset = inode_num % inodes_per_block;

    uint8_t block_buffer[BLOCK_SIZE];
    int res = vdisk_read(disk, inode_block, block_buffer);
    if (res != 0) {
        return res;
    }

    inode_t *inode = (inode_t *)(block_buffer + (inode_offset * sizeof(inode_t)));

    uint32_t end_pos = offset + len;
    uint32_t original_size = inode->size;
    uint32_t new_size = (end_pos > original_size) ? end_pos : original_size;

    uint32_t start_block = offset / BLOCK_SIZE;
    uint32_t end_block = (end_pos - 1) / BLOCK_SIZE;

    uint32_t ptrs_per_block = BLOCK_SIZE / sizeof(uint32_t);
    uint32_t max_blocks = 4 + ptrs_per_block + ptrs_per_block * ptrs_per_block;
    uint32_t max_file_size = max_blocks * BLOCK_SIZE;

    if (end_pos > max_file_size) {
        len = max_file_size - offset;
        end_pos = max_file_size;
        new_size = (end_pos > original_size) ? end_pos : original_size;
        end_block = (end_pos - 1) / BLOCK_SIZE;

        if (len <= 0) {
            return 0;
        }
    }

    int bytes_written = 0;
    uint32_t current_offset = offset;
    uint8_t temp_buffer[BLOCK_SIZE];

    for (int i = 0; i < 4 && bytes_written < len; i++) {
        if (start_block > i) {
            continue;
        }

        if (inode->direct[i] == 0) {
            int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
            if (free_block < 0) {
                if (bytes_written > 0) {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0) {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->direct[i] = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        res = vdisk_read(disk, inode->direct[i], temp_buffer);
        if (res != 0) {
            return bytes_written > 0 ? bytes_written : res;
        }

        uint32_t block_offset = current_offset % BLOCK_SIZE;
        uint32_t block_available = BLOCK_SIZE - block_offset;
        int block_bytes_to_write = (len - bytes_written < block_available) ?
                                   (len - bytes_written) : block_available;

        memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

        res = vdisk_write(disk, inode->direct[i], temp_buffer);
        if (res != 0) {
            return bytes_written > 0 ? bytes_written : res;
        }

        bytes_written += block_bytes_to_write;
        current_offset += block_bytes_to_write;
    }

    if (bytes_written < len) {
        uint32_t indirect_start_block = 4;

        if (inode->indirect1 == 0 && start_block <= indirect_start_block + ptrs_per_block - 1) {
            int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
            if (free_block < 0) {
                if (bytes_written > 0) {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0) {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->indirect1 = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        if (inode->indirect1 != 0) {
            uint8_t indirect_buffer[BLOCK_SIZE];
            res = vdisk_read(disk, inode->indirect1, indirect_buffer);
            if (res != 0) {
                return bytes_written > 0 ? bytes_written : res;
            }

            uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
            int buffer_modified = 0;

            for (uint32_t i = 0; i < ptrs_per_block && bytes_written < len; i++) {
                uint32_t logical_block = indirect_start_block + i;

                if (start_block > logical_block) {
                    continue;
                }

                if (block_ptrs[i] == 0) {
                    int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
                    if (free_block < 0) {
                        if (buffer_modified) {
                            vdisk_write(disk, inode->indirect1, indirect_buffer);
                        }
                        if (bytes_written > 0) {
                            inode->size = new_size;
                            vdisk_write(disk, inode_block, block_buffer);
                            vdisk_sync(disk);
                        }
                        return bytes_written > 0 ? bytes_written : free_block;
                    }

                    clear_block(temp_buffer);
                    res = vdisk_write(disk, free_block, temp_buffer);
                    if (res != 0) {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    block_ptrs[i] = free_block;
                    buffer_modified = 1;
                    set_bitmap(block_bitmap, free_block);
                }

                res = vdisk_read(disk, block_ptrs[i], temp_buffer);
                if (res != 0) {
                    return bytes_written > 0 ? bytes_written : res;
                }

                uint32_t block_offset = current_offset % BLOCK_SIZE;
                uint32_t block_available = BLOCK_SIZE - block_offset;
                int block_bytes_to_write = (len - bytes_written < block_available) ?
                                         (len - bytes_written) : block_available;

                memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

                res = vdisk_write(disk, block_ptrs[i], temp_buffer);
                if (res != 0) {
                    return bytes_written > 0 ? bytes_written : res;
                }

                bytes_written += block_bytes_to_write;
                current_offset += block_bytes_to_write;
            }

            if (buffer_modified) {
                res = vdisk_write(disk, inode->indirect1, indirect_buffer);
                if (res != 0) {
                    return bytes_written > 0 ? bytes_written : res;
                }
            }
        }
    }

    if (bytes_written < len) {
        uint32_t indirect2_start_block = 4 + ptrs_per_block; // After direct and indirect1 blocks

        if (inode->indirect2 == 0 && start_block <= indirect2_start_block + ptrs_per_block * ptrs_per_block - 1) {
            int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
            if (free_block < 0) {
                if (bytes_written > 0) {
                    inode->size = new_size;
                    vdisk_write(disk, inode_block, block_buffer);
                    vdisk_sync(disk);
                }
                return bytes_written > 0 ? bytes_written : free_block;
            }

            clear_block(temp_buffer);
            res = vdisk_write(disk, free_block, temp_buffer);
            if (res != 0) {
                return bytes_written > 0 ? bytes_written : res;
            }

            inode->indirect2 = free_block;
            set_bitmap(block_bitmap, free_block);
        }

        if (inode->indirect2 != 0) {
            uint8_t doubly_indirect_buffer[BLOCK_SIZE];
            res = vdisk_read(disk, inode->indirect2, doubly_indirect_buffer);
            if (res != 0) {
                return bytes_written > 0 ? bytes_written : res;
            }

            uint32_t *indirect_ptrs = (uint32_t *)doubly_indirect_buffer;
            int buffer_modified = 0;

            for (uint32_t i = 0; i < ptrs_per_block && bytes_written < len; i++) {
                uint32_t start_logical_block = indirect2_start_block + i * ptrs_per_block;
                uint32_t end_logical_block = start_logical_block + ptrs_per_block - 1;

                if (start_block > end_logical_block) {
                    continue;
                }

                if (indirect_ptrs[i] == 0) {
                    int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
                    if (free_block < 0) {
                        if (buffer_modified) {
                            vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                        }
                        if (bytes_written > 0) {
                            inode->size = new_size;
                            vdisk_write(disk, inode_block, block_buffer);
                            vdisk_sync(disk);
                        }
                        return bytes_written > 0 ? bytes_written : free_block;
                    }

                    clear_block(temp_buffer);
                    res = vdisk_write(disk, free_block, temp_buffer);
                    if (res != 0) {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    indirect_ptrs[i] = free_block;
                    buffer_modified = 1;
                    set_bitmap(block_bitmap, free_block);
                }

                uint8_t indirect_buffer[BLOCK_SIZE];
                res = vdisk_read(disk, indirect_ptrs[i], indirect_buffer);
                if (res != 0) {
                    return bytes_written > 0 ? bytes_written : res;
                }

                uint32_t *block_ptrs = (uint32_t *)indirect_buffer;
                int indirect_buffer_modified = 0;

                for (uint32_t j = 0; j < ptrs_per_block && bytes_written < len; j++) {
                    uint32_t logical_block = start_logical_block + j;

                    if (start_block > logical_block) {
                        continue; // Skip blocks before our starting offset
                    }

                    if (block_ptrs[j] == 0) {
                        int free_block = find_free_bitmap(block_bitmap, superblock.num_blocks);
                        if (free_block < 0) {
                            if (indirect_buffer_modified) {
                                vdisk_write(disk, indirect_ptrs[i], indirect_buffer);
                            }
                            if (buffer_modified) {
                                vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                            }
                            if (bytes_written > 0) {
                                inode->size = new_size;
                                vdisk_write(disk, inode_block, block_buffer);
                                vdisk_sync(disk);
                            }
                            return bytes_written > 0 ? bytes_written : free_block;
                        }

                        clear_block(temp_buffer);
                        res = vdisk_write(disk, free_block, temp_buffer);
                        if (res != 0) {
                            return bytes_written > 0 ? bytes_written : res;
                        }

                        block_ptrs[j] = free_block;
                        indirect_buffer_modified = 1;
                        set_bitmap(block_bitmap, free_block);
                    }

                    res = vdisk_read(disk, block_ptrs[j], temp_buffer);
                    if (res != 0) {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    uint32_t block_offset = current_offset % BLOCK_SIZE;
                    uint32_t block_available = BLOCK_SIZE - block_offset;
                    int block_bytes_to_write = (len - bytes_written < block_available) ?
                                             (len - bytes_written) : block_available;

                    memcpy(temp_buffer + block_offset, data + bytes_written, block_bytes_to_write);

                    res = vdisk_write(disk, block_ptrs[j], temp_buffer);
                    if (res != 0) {
                        return bytes_written > 0 ? bytes_written : res;
                    }

                    bytes_written += block_bytes_to_write;
                    current_offset += block_bytes_to_write;
                }

                if (indirect_buffer_modified) {
                    res = vdisk_write(disk, indirect_ptrs[i], indirect_buffer);
                    if (res != 0) {
                        return bytes_written > 0 ? bytes_written : res;
                    }
                }
            }

            if (buffer_modified) {
                res = vdisk_write(disk, inode->indirect2, doubly_indirect_buffer);
                if (res != 0) {
                    return bytes_written > 0 ? bytes_written : res;
                }
            }
        }
    }

    if (new_size > original_size) {
        inode->size = new_size;
    }

    res = vdisk_write(disk, inode_block, block_buffer);
    if (res != 0) {
        return bytes_written > 0 ? bytes_written : res;
    }

    vdisk_sync(disk);
    return bytes_written;
}

void fs_core_init(void) {
    printf("fs_core_init appelé\n");
}
