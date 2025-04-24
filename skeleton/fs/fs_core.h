#ifndef FS_CORE_H
#define FS_CORE_H

#include <stdint.h>
#include <stdio.h>
#include "../include/vdisk.h"

void fs_core_init(void);

int core_format(char *disk_name, int inodes);

int core_mount(DISK *disk);

int core_unmount(DISK *disk);

int core_create(DISK *disk);

int core_delete(DISK *disk, int inode_num);

int core_stat(DISK *disk, int inode_num);

int core_read(DISK *disk, int inode_num, uint8_t *data, int len, int offset);

int core_write(DISK *disk, int inode_num, uint8_t *data, int len, int offset);

#endif
