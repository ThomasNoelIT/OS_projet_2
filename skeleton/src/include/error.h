#ifndef ERROR_H
#define ERROR_H

extern const int vdisk_ENODISK;
extern const int vdisk_EACCESS;
extern const int vdisk_ENOEXIST;
extern const int vdisk_EEXCEED;
extern const int vdisk_ESECTOR;

// VDisk Errors
extern const int vdisk_ENOSPACE;
extern const int vdisk_EINVAL;

// FS API Errors
extern const int ERR_NO_DISK_MOUNTED;
extern const int ERR_DISK_ALREADY_MOUNTED;
extern const int ERR_INVALID_ARGUMENT;
extern const int ERR_INODE_NOT_FOUND;
extern const int ERR_INODE_IN_USE;
extern const int ERR_DISK_FORMAT_ERROR;
extern const int ERR_MEMORY_ALLOCATION;
extern const int ERR_INODE_NOT_IN_USE;
extern const int ERR_IO;

#endif
