#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "../include/fs.h"
#include "../include/vdisk.h"
#include "../include/error.h"
#include "fs_core.h"
#include "fs_utils.h"

// Static global pointer to the mounted disk (only one at a time allowed)
static DISK mounted_disk;
static int is_disk_mounted = 0;

// ----------------------- FORMAT ------------------------
int format(const char *disk_name, int inodes)
{
    if (is_disk_mounted)
        return ERR_DISK_ALREADY_MOUNTED;
    if (inodes <= 0)
        inodes = 1;
    return core_format(disk_name, inodes);
}

// ------------------------ MOUNT ------------------------
int mount(const char *disk_name)
{
    if (is_disk_mounted)
        return ERR_DISK_ALREADY_MOUNTED;

    int res = vdisk_on(disk_name, &mounted_disk);
    if (res != 0)
        return res;

    res = core_mount(&mounted_disk);
    if (res != 0)
    {
        vdisk_off(&mounted_disk);
        return res;
    }

    is_disk_mounted = 1;
    return 0;
}

int is_mounted()
{
    return is_disk_mounted;
}

// ------------------------ UNMOUNT ----------------------
int unmount()
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;

    int res = core_unmount(&mounted_disk);
    if (res == 0)
    {
        vdisk_off(&mounted_disk);
        is_disk_mounted = 0;
    }
    return res;
}

// ------------------------ CREATE -----------------------
int create()
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;
    return core_create(&mounted_disk);
}

// ------------------------ DELETE -----------------------
int delete(int inode_num)
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;
    return core_delete(&mounted_disk, inode_num);
}

// ------------------------ STAT -------------------------
int stat(int inode_num)
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;
    return core_stat(&mounted_disk, inode_num);
}

// ------------------------ READ -------------------------
int read(int inode_num, uint8_t *data, int len, int offset)
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;
    if (data == NULL || len < 0 || offset < 0)
        return ERR_INVALID_ARGUMENT;
    return core_read(&mounted_disk, inode_num, data, len, offset);
}

// ------------------------ WRITE ------------------------
int write(int inode_num, uint8_t *data, int len, int offset)
{
    if (!is_disk_mounted)
        return ERR_NO_DISK_MOUNTED;
    if (data == NULL || len < 0 || offset < 0)
        return ERR_INVALID_ARGUMENT;
    return core_write(&mounted_disk, inode_num, data, len, offset);
}
