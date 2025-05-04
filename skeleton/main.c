#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "include/fs.h"
#include "include/error.h"

#define BUFFER_SIZE 4096

void print_error(int error_code) {
    if (error_code != 0) {
      return;
    }
    printf("Error code: ");

    switch (error_code) {
        case vdisk_ENODISK:
            printf("No disk\n");
            break;
        case vdisk_EACCESS:
            printf("Access denied\n");
            break;
        case vdisk_ENOEXIST:
            printf("Disk does not exist\n");
            break;
        case vdisk_EEXCEED:
            printf("Sector exceeds disk size\n");
            break;
        case vdisk_ESECTOR:
            printf("Damaged sector\n");
            break;
        case vdisk_ENOSPACE:
            printf("No space left on disk\n");
            break;
        case ERR_NO_DISK_MOUNTED:
            printf("No disk mounted\n");
            break;
        case ERR_DISK_ALREADY_MOUNTED:
            printf("Disk already mounted\n");
            break;
        case ERR_INVALID_ARGUMENT:
            printf("Invalid argument\n");
            break;
        case ERR_INODE_NOT_FOUND:
            printf("Inode not found\n");
            break;
        case ERR_INODE_IN_USE:
            printf("Inode already in use\n");
            break;
        case ERR_DISK_FORMAT_ERROR:
            printf("Disk format error\n");
            break;
        case ERR_MEMORY_ALLOCATION:
            printf("Memory allocation error\n");
            break;
        default:
            printf("Unknown error (code %d)\n", error_code);
    }
}

void test_basic_file_operations(const char* disk_name) {
    int result;
    uint8_t write_buffer[BUFFER_SIZE];
    uint8_t read_buffer[BUFFER_SIZE];

    printf("\n=== Testing Basic File Operations ===\n");

    // Create
    printf("Creating a file...\n");
    int inode = create();
    if (inode < 0) {
        print_error(inode);
        return;
    }

    memset(write_buffer, 'A', 1024);
    memset(write_buffer + 1024, 'B', 1024);

    printf("Writing 2048 bytes to the file...\n");
    result = write(inode, write_buffer, 2048, 0);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("Wrote %d bytes\n", result);

    // Check file size
    result = stat(inode);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("File size: %d bytes\n", result);

    // Read
    printf("Readinf file content...\n");
    memset(read_buffer, 0, BUFFER_SIZE);
    result = read(inode, read_buffer, 2048, 0);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("Read %d bytes\n");

    // Verify content
    if (memcmp(write_buffer, read_buffer, result) == 0) {
        printf("Data verification: SUCCESS\n");
    } else {
        printf("Data verification: FAILED\n");
    }

    // Test offset writing
    printf("Writing at offset 3000...\n");
    memset(write_buffer, 'C', 512);
    result = write(inode, write_buffer, 512, 3000);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("Wrote %d bytes at offset 3000\n", result);

    result = stat(inode);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("Updated file size: %d bytes\n", result);

    // Read from offset
    printf("Reading from offset 3000...\n");
    memset(read_buffer, 0, BUFFER_SIZE);
    result = read(inode, read_buffer, 512, 3000);
    if (result < 0) {
        print_error(result);
        return;
    }
    
    // Verify content at offset
    if (memcmp(write_buffer, read_buffer, result) == 0) {
        printf("Offset data verification: SUCCESS\n");
    } else {
        printf("Offset data verification: FAILED\n");
    }

    // Delete
    printf("Deleting the file...\n");
    result = delete(inode);
    if (result < 0) {
        print_error(result);
        return;
    }
    printf("File deleted successfully\n");

    // Try to acces deleted file
    printf("Trying to access deleted file...\n");
    result = stat(inode);
    print_error(result);
}

int main(int argc, char *argv[]) {
    const char *disk_name = "disk_image.bin";
    int num_inodes = 64;
    int result;

    if (argc > 1) {
        disk_name = argv[1];
    }
    if (argc > 2) {
        num_inodes = atoi(argv[2]);
    }

    printf("===== SSFS Testing Program =====\n");
    printf("Disk image: %s\n", disk_name);
    printf("Number of inodes :%d\n", num_inodes);

    // Format
    printf("\nFormatting disk...\n");
    result = format(disk_name, num_inodes);
    if (result < 0) {
        print_error(result);
        return 1;
    }
    printf("Disk formatted successfully\n");

    // Mount the disk
    printf("\nMounting the disk...\n");
    result = mount(disk_name);
    if (result < 0) {
        print_error(result);
        return 1;
    }
    printf("Disk mounted successfully\n");

    // Run tests
    test_basic_file_operations(disk_name);

    // Unmount the disk
    printf("\nUnmounting the disk...\n");
    result = unmount();
    if (result < 0) {
        print_error(result);
        return 1;
    }
    printf("Disk unmounted successfully\n");
    printf("\n===== Testing complete =====\n");
    return 0;
    // fs_core_init();
    // fs_create("fichier1");
    // fs_write("fichier1");
    // fs_read("fichier1");
    // fs_debug();
    return 0;
}
