#ifndef FS_CORE_WRITE_H
#define FS_CORE_WRITE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vdisk.h"
#include "error.h"
#include "fs_utils.h"
#include "fs_core.h"

int fs_core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset, int total_inodes, uint8_t *inode_bitmap);

#endif
