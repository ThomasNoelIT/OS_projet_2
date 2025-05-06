#ifndef FS_H
#define FS_H

#include <stdint.h>

// API file system

// Format a new virtual disk with 'inodes' number of inodes.
// If inodes <= 0, default to 1.
int format(const char *disk_name, int inodes);

// Mount a virtual disk.
int mount(const char *disk_name);

// Unmount the currently mounted disk.
int unmount();

// Create a new file/inode. Returns its inode number or error code.
int create();

// Delete an inode. Returns 0 on success or an error code.
int delete(int inode_num);

// Get the size of a file/inode in bytes. Returns size or error.
int stat(int inode_num);

// Read 'len' bytes from inode starting at 'offset' into 'data' buffer.
int read(int inode_num, uint8_t *data, int len, int offset);

// Write 'len' bytes from 'data' buffer into inode starting at 'offset'.
int write(int inode_num, uint8_t *data, int len, int offset);

// Optional: return 1 if a disk is currently mounted, 0 otherwise.
int is_mounted();

#endif // FS_H
