#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "include/fs.h"
#include "include/error.h"

#define BUFFER_SIZE 4096

void print_error(int error_code)
{
    if (error_code >= 0)
        return;

    printf("Error: ");
    if (error_code == vdisk_ENODISK)
    {
        printf("No disk\n");
    }
    else if (error_code == vdisk_EACCESS)
    {
        printf("Access denied\n");
    }
    else if (error_code == vdisk_ENOEXIST)
    {
        printf("Disk does not exist\n");
    }
    else if (error_code == vdisk_EEXCEED)
    {
        printf("Sector exceeds disk size\n");
    }
    else if (error_code == vdisk_ESECTOR)
    {
        printf("Damaged sector\n");
    }
    else if (error_code == vdisk_ENOSPACE)
    {
        printf("No space left on disk\n");
    }
    else if (error_code == ERR_NO_DISK_MOUNTED)
    {
        printf("No disk mounted\n");
    }
    else if (error_code == ERR_DISK_ALREADY_MOUNTED)
    {
        printf("Disk already mounted\n");
    }
    else if (error_code == ERR_INVALID_ARGUMENT)
    {
        printf("Invalid argument\n");
    }
    else if (error_code == ERR_INODE_NOT_FOUND)
    {
        printf("Inode not found\n");
    }
    else if (error_code == ERR_INODE_IN_USE)
    {
        printf("Inode already in use\n");
    }
    else if (error_code == ERR_DISK_FORMAT_ERROR)
    {
        printf("Disk format error\n");
    }
    else if (error_code == ERR_MEMORY_ALLOCATION)
    {
        printf("Memory allocation error\n");
    }
    else if (error_code == ERR_INODE_NOT_IN_USE)
    {
        printf("Inode not in use");
    }
    else if (error_code == ERR_IO)
    {
        printf("I/O error\n");
    }
    else if (error_code == ERR_DISK_FORMAT_ERROR)
    {
        printf("Disk format error\n");
    }
    else if (error_code == ERR_INODE_NOT_FOUND)
    {
        printf("Inode not found\n");
    }
    else
    {
        printf("Unknown error (code %d)\n", error_code);
    }
}

void test_basic_file_operations()
{
    int result;
    uint8_t write_buffer[BUFFER_SIZE];
    uint8_t read_buffer[BUFFER_SIZE];

    // Create
    printf("Creating a file...\n");
    int inode = create();
    printf("Inode number: %d\n", inode);
    if (inode < 0)
    {
        print_error(inode);
        return;
    }

    memset(write_buffer, 'A', 1024);
    memset(write_buffer + 1024, 'B', 1024);

    printf("Writing 2048 bytes to the file...\n");
    result = write(inode, write_buffer, 2048, 0);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("Wrote %d bytes\n", result);

    // Check file size
    result = stat(inode);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("File size: %d bytes\n", result);

    // Read
    printf("Reading file content...\n");
    memset(read_buffer, 0, BUFFER_SIZE);
    result = read(inode, read_buffer, 2048, 0);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("Read %d bytes\n", result);

    // Verify content
    if (memcmp(write_buffer, read_buffer, result) == 0)
    {
        printf("Data verification: SUCCESS\n");
    }
    else
    {
        printf("Data verification: FAILED\n");
    }

    // Test offset writing
    printf("Writing at offset 3000...\n");
    memset(write_buffer, 'C', 512);
    result = write(inode, write_buffer, 512, 3000);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("Wrote %d bytes at offset 3000\n", result);

    result = stat(inode);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("Updated file size: %d bytes\n", result);

    // Read from offset
    printf("Reading from offset 3000...\n");
    memset(read_buffer, 0, BUFFER_SIZE);
    result = read(inode, read_buffer, 512, 3000);
    if (result < 0)
    {
        print_error(result);
        return;
    }

    // Verify content at offset
    if (memcmp(write_buffer, read_buffer, result) == 0)
    {
        printf("Offset data verification: SUCCESS\n");
    }
    else
    {
        printf("Offset data verification: FAILED\n");
    }

    // Delete
    printf("Deleting the file...\n");
    result = delete(inode);
    if (result < 0)
    {
        print_error(result);
        return;
    }
    printf("File deleted successfully\n");

    // Try to acces deleted file
    printf("Trying to access deleted file...\n");
    result = stat(inode);
    print_error(result);
    if (result < 0)
    {
        printf("File not found as expected\n");
    }
    else
    {
        printf("Unexpected success in accessing deleted file\n");
    }
}

void test_multiple_files()
{
    int inodes[5];
    int result;
    uint8_t buffer[BUFFER_SIZE];

    printf("\n=== Testing Multiple Files ===\n");

    // Create multiple files
    printf("Creating 5 files...\n");
    for (int i = 0; i < 5; i++)
    {
        inodes[i] = create();
        if (inodes[i] < 0)
        {
            print_error(inodes[i]);
            return;
        }
        printf("Created file with inode %d\n", inodes[i]);

        // Write unique content to each file
        memset(buffer, 'A' + i, 1024);
        result = write(inodes[i], buffer, 1024, 0);
        if (result < 0)
        {
            print_error(result);
            return;
        }
    }

    // Verify each file
    printf("Verifying file contents...\n");
    for (int i = 0; i < 5; i++)
    {
        memset(buffer, 0, BUFFER_SIZE);
        result = read(inodes[i], buffer, 1024, 0);
        if (result < 0)
        {
            print_error(result);
            return;
        }

        // Check if all bytes have the expected value
        int valid = 1;
        for (int j = 0; j < 1024; j++)
        {
            if (buffer[j] != ('A' + i))
            {
                valid = 0;
                break;
            }
        }

        printf("File %d verification: %s\n", i, valid ? "SUCCESS" : "FAILED");
    }

    // Delete files
    printf("Deleting files...\n");
    for (int i = 0; i < 5; i++)
    {
        result = delete(inodes[i]);
        if (result < 0)
        {
            print_error(result);
            return;
        }
        printf("Deleted file with inode %d\n", inodes[i]);
    }
}

void test_large_file()
{
    int inode, result;
    uint8_t *large_buffer;
    uint8_t *verify_buffer;
    const int large_size = 100 * 1024; // 100 KB

    printf("\n=== Testing Large File Handling ===\n");

    // Allocate buffers
    large_buffer = malloc(large_size);
    verify_buffer = malloc(large_size);

    if (!large_buffer || !verify_buffer)
    {
        printf("Error: Failed to allocate memory for large file test\n");
        if (large_buffer)
            free(large_buffer);
        if (verify_buffer)
            free(verify_buffer);
        return;
    }

    // Initialize buffer with pattern
    for (int i = 0; i < large_size; i++)
    {
        large_buffer[i] = i % 256;
    }

    // Create a file
    inode = create();
    if (inode < 0)
    {
        print_error(inode);
        free(large_buffer);
        free(verify_buffer);
        return;
    }
    printf("Created file with inode %d\n", inode);

    // Write large data in chunks
    printf("Writing %d KB of data...\n", large_size / 1024);
    int chunk_size = 8 * 1024; // 8 KB chunks
    int total_written = 0;

    for (int offset = 0; offset < large_size; offset += chunk_size)
    {
        int bytes_to_write = (offset + chunk_size <= large_size) ? chunk_size : (large_size - offset);
        result = write(inode, large_buffer + offset, bytes_to_write, offset);
        if (result < 0)
        {
            print_error(result);
            free(large_buffer);
            free(verify_buffer);
            return;
        }
        total_written += result;
        printf("Progress: %d%% (%d KB / %d KB)\r", total_written * 100 / large_size,
               total_written / 1024, large_size / 1024);
    }
    printf("\nWrote %d bytes in total\n", total_written);

    // Check file size
    result = stat(inode);
    if (result < 0)
    {
        print_error(result);
        free(large_buffer);
        free(verify_buffer);
        return;
    }
    printf("File size: %d bytes\n", result);

    // Read back and verify
    printf("Reading and verifying data...\n");
    int total_read = 0;

    for (int offset = 0; offset < large_size; offset += chunk_size)
    {
        int bytes_to_read = (offset + chunk_size <= large_size) ? chunk_size : (large_size - offset);
        memset(verify_buffer + offset, 0, bytes_to_read);
        result = read(inode, verify_buffer + offset, bytes_to_read, offset);
        if (result < 0)
        {
            print_error(result);
            free(large_buffer);
            free(verify_buffer);
            return;
        }
        total_read += result;
        printf("Progress: %d%% (%d KB / %d KB)\r", total_read * 100 / large_size,
               total_read / 1024, large_size / 1024);
    }
    printf("\nRead %d bytes in total\n", total_read);

    // Verify content
    if (memcmp(large_buffer, verify_buffer, large_size) == 0)
    {
        printf("Large file verification: SUCCESS\n");
    }
    else
    {
        printf("Large file verification: FAILED\n");
        // Find first mismatch
        for (int i = 0; i < large_size; i++)
        {
            if (large_buffer[i] != verify_buffer[i])
            {
                printf("First mismatch at offset %d: wrote %d, read %d\n",
                       i, large_buffer[i], verify_buffer[i]);
                break;
            }
        }
    }

    // Clean up
    delete(inode);
    free(large_buffer);
    free(verify_buffer);
}

void test_extract_file(int inode_num, const char *output_file)
{
    printf("\n=== Testing Extracting File ===\n");
    printf("Extracting inode %d to file %s\n", inode_num, output_file);

    // Get file size
    int file_size = stat(inode_num);
    if (file_size < 0)
    {
        print_error(file_size);
        return;
    }

    printf("File size: %d bytes\n", file_size);

    // Allocate buffer
    uint8_t *buffer = malloc(file_size);
    if (!buffer)
    {
        printf("Error: Failed to allocate memory\n");
        return;
    }

    // Read file content
    printf("Attempting to read file with inode %d (size: %d bytes)\n", inode_num, file_size);
    int result = read(inode_num, buffer, file_size, 0);
    if (result < 0)
    {
        print_error(result);
        free(buffer);
        return;
    }

    printf("Read %d bytes\n", result);
    printf("First 16 bytes of file: \n");
    for (int i = 0; i < 16 && i < result; i++)
    {
        printf("%02x ", buffer[i]);
    }
    printf("\n");

    // Write to output file
    FILE *output = fopen(output_file, "wb");
    if (!output)
    {
        printf("Error: Could not create output file\n");
        free(buffer);
        return;
    }

    if (fwrite(buffer, 1, result, output) != (size_t)result)
    {
        printf("Error: Failed to write output file\n");
        fclose(output);
        free(buffer);
        return;
    }

    fclose(output);
    free(buffer);

    printf("File successfully extracted!\n");
}

void remount_disk(const char *disk_name, int num_inodes)
{
    int result;

    printf("\nUnmounting the disk if mounted...\n");
    result = unmount();
    if (result < 0)
    {
        printf("Disk may not be mounted, continuing...\n");
    }
    else
    {
        printf("Disk unmounted successfully\n");
    }

    printf("Formatting the disk...\n");
    result = format((char *)disk_name, num_inodes);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk formatted successfully\n");

    printf("Mounting the disk...\n");
    result = mount((char *)disk_name);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk mounted successfully\n");
}

void run_all_tests(const char *disk_name)
{
    // Tests nécessitant un disque monté
    printf("\n=== Testing Basic File Operations ===\n");

    remount_disk(disk_name, 64);
    test_basic_file_operations();
    test_multiple_files();
    test_large_file();

    unmount();
}

void run_extract_mode(const char *disk_name, int inode_num, const char *output_file)
{
    int result;

    printf("Extract mode - Disk: %s, Inode: %d, Output: %s\n", disk_name, inode_num, output_file);

    printf("\nMounting disk...\n");
    result = mount(disk_name);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk mounted successfully\n");

    printf("Entering extraction function\n");
    test_extract_file(inode_num, output_file);
    printf("Exiting extraction function\n");

    printf("\nUnmounting disk...\n");
    result = unmount();
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk unmounted successfully\n");
}

void run_format_and_mount_tests(const char *disk_name, int num_inodes)
{
    int result;

    printf("===== SSFS Format and Mount =====\n");
    printf("Disk image: %s\n", disk_name);
    printf("Number of inodes :%d\n", num_inodes);

    printf("\nFormatting disk...\n");
    result = format(disk_name, num_inodes);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk formatted successfully\n");

    printf("\nMounting the disk...\n");
    result = mount(disk_name);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk mounted successfully\n");
}

int main(int argc, char *argv[])
{
    const char *disk_name = "disk_image.bin";
    int num_inodes = 64;

    if (argc < 2)
    {
        printf("Usage:\n");
        printf("  Testing mode: %s [disk_name] [num_inodes]\n", argv[0]);
        printf("  Extract mode: %s disk_name extract inode_num output_file\n", argv[0]);
        return 1;
    }

    if (argc >= 5 && strcmp(argv[2], "extract") == 0)
    {
        int inode_num = atoi(argv[3]);
        const char *output_file = argv[4];
        run_extract_mode(argv[1], inode_num, output_file);
        return 0;
    }

    if (argc > 1)
        disk_name = argv[1];
    if (argc > 2)
        num_inodes = atoi(argv[2]);

    run_format_and_mount_tests(disk_name, num_inodes);
    run_all_tests(disk_name);

    printf("\n===== Testing complete =====\n");
    return 0;
}
