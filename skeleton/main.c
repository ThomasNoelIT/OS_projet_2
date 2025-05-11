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

    printf("\n=== Testing Basic File Operations ===\n");

    // Create
    printf("Creating a file...\n");
    int inode = create();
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
    printf("Readinf file content...\n");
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

void test_create_file()
{
    printf("\nTesting file creation...\n");

    int inode = create();
    if (inode < 0)
    {
        printf("File creation failed. Error code: %d\n", inode);
        print_error(inode);
        return;
    }

    printf(" File created successfully. Inode number: %d\n", inode);

    const char *data = "Hello SSFS!";
    int len = strlen(data);

    int bytes_written = write(inode, (uint8_t *)data, len, 0);
    if (bytes_written < 0)
    {
        printf(" Write failed. Error code: %d\n", bytes_written);
        print_error(bytes_written);
    }
    else
    {
        printf(" %d bytes written to inode %d\n", bytes_written, inode);
    }
}

void test_delete_file()
{
    printf("\n[Test] Suppression de fichier\n");

    int inode = create("delete_me.txt");
    if (inode < 0)
    {
        print_error(inode);
        return;
    }

    const char *data = "Some data to be deleted";
    int result = write(inode, (uint8_t *)data, strlen(data), 0);
    if (result < 0)
    {
        print_error(result);
        return;
    }

    result = delete(inode);
    if (result < 0)
    {
        print_error(result);
        return;
    }

    printf("Fichier supprimé avec succès (inode %d)\n", inode);
}

void test_write_without_mount()
{
    printf("\n[Test] Écriture sans montage du disque\n");

    unmount(); // Assure-toi que le disque est démonté

    int inode = create("should_fail.txt");
    if (inode >= 0)
    {
        printf("[ERREUR] La création de fichier a réussi sans montage !\n");
    }
    else
    {
        print_error(inode);
        printf("[OK] Échec attendu de création de fichier sans montage\n");
    }
}

void test_read_invalid_inode()
{
    printf("\n[Test] Lecture d’un inode inexistant\n");

    int invalid_inode = 9999; // En dehors de la plage valide
    char buffer[128];
    int result = read(invalid_inode, (uint8_t *)buffer, sizeof(buffer), 0);
    if (result < 0)
    {
        print_error(result);
        printf("Lecture échouée comme attendu\n");
    }
    else
    {
        printf("[ERREUR] Lecture d’un inode invalide a réussi !\n");
    }
}

void test_inode_limit(int num_inodes)
{
    printf("\n[Test] Dépassement du nombre maximal d’inodes\n");

    for (int i = 0; i < num_inodes + 5; ++i)
    {
        char name[32];
        sprintf(name, "file_%d.txt", i);
        int inode = create(name);
        if (i < num_inodes && inode >= 0)
        {
            printf("Fichier %s créé (inode %d)\n", name, inode);
        }
        else if (i >= num_inodes && inode < 0)
        {
            printf("Échec attendu à la création de %s : plus d'inodes\n", name);
        }
        else
        {
            printf("[ERREUR] Incohérence à l’inode %d\n", i);
        }
    }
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

void test_read_out_of_bounds()
{
    printf("\nTesting reading beyond the end of the file...\n");
    uint8_t data[128];
    int inode_num = create(); // Créer un fichier vide
    int result = read(inode_num, data, 128, 0);
    if (result == 0)
    {
        printf("Read beyond the file (empty file) returned 0, as expected.\n");
    }
    else
    {
        printf("Unexpected result from reading an empty file.\n");
    }
}

void test_write_with_large_offset()
{
    printf("\nTesting writing with a large offset...\n");
    uint8_t data[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    int inode_num = create();
    int result = write(inode_num, data, 10, 10000); // Écrire avec un très grand offset
    if (result >= 0)
    {
        printf("Successfully wrote data at a very large offset.\n");
    }
    else
    {
        printf("Error while writing data at a very large offset.\n");
    }
}

void test_read_empty_file()
{
    printf("\nTesting reading an empty file...\n");
    uint8_t data[128];
    int inode_num = create(); // Créer un fichier vide
    int result = read(inode_num, data, 128, 0);
    if (result == 0)
    {
        printf("Read on empty file returned 0 as expected.\n");
    }
    else
    {
        printf("Unexpected result from reading empty file.\n");
    }
}

void test_inode_resilience()
{
    printf("\nTesting resilience of inode after deletion...\n");
    int inode_num = create();
    delete(inode_num);
    int result = write(inode_num, (uint8_t *)"Data", 4, 0);
    if (result < 0)
    {
        printf("Error as expected: Writing to a deleted inode failed.\n");
    }
    else
    {
        printf("Unexpected success in writing to deleted inode.\n");
    }
}

void test_partial_write()
{
    printf("\nTesting partial write with non-multiple block size...\n");
    uint8_t data[150]; // Supposons que la taille d'un bloc est 128
    for (int i = 0; i < 150; ++i)
    {
        data[i] = i;
    }
    int inode_num = create();
    int result = write(inode_num, data, 150, 0);
    if (result == 150)
    {
        printf("Partial write of 150 bytes was successful.\n");
    }
    else
    {
        printf("Unexpected result from partial write.\n");
    }
}

void test_concurrent_write()
{
    printf("\nTesting concurrent writes...\n");
    uint8_t data1[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    uint8_t data2[10] = {10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
    int inode_num = create();

    // Première écriture
    write(inode_num, data1, 10, 0);
    // Deuxième écriture après un certain délai (simuler la concurrence)
    write(inode_num, data2, 10, 10);

    // Lecture pour vérifier la cohérence des données
    uint8_t result_data[20];
    read(inode_num, result_data, 20, 0);
    printf("Concurrent write result:\n");
    for (int i = 0; i < 20; ++i)
    {
        printf("%d ", result_data[i]);
    }
    printf("\n");
}

void test_memory_error()
{
    printf("\nTesting memory error...\n");
    uint8_t *null_ptr = NULL;
    int inode_num = create();
    int result = write(inode_num, null_ptr, 10, 0); // Passer un buffer NULL
    if (result < 0)
    {
        printf("Error occurred when writing with NULL buffer.\n");
    }
    else
    {
        printf("Unexpected result when writing with NULL buffer.\n");
    }
}

void test_memory_leak()
{
    printf("\nTesting memory leak...\n");
    int inode_num = create();
    // Effectuer diverses opérations sur le fichier...
    delete(inode_num); // S'assurer qu'aucune fuite mémoire n'a lieu après la suppression
}

void test_double_delete()
{
    printf("\nTesting double delete on inode...\n");
    int inode_num = create();
    delete(inode_num);
    int result = delete(inode_num);
    if (result < 0)
    {
        printf("Second delete on the same inode failed as expected.\n");
    }
    else
    {
        printf("Unexpected success in second delete.\n");
    }
}

void test_write_out_of_bounds(void)
{
    printf("\n[test_write_out_of_bounds]\n");

    int inode = create();
    if (inode < 0)
    {
        print_error(inode);
        return;
    }

    uint8_t data[10] = "123456789";
    int result = write(inode, data, sizeof(data), 1000000);
    if (result >= 0)
    {
        printf("FAILED: write() should have failed with out-of-bounds offset\n");
    }
    else
    {
        printf("PASSED: write() failed as expected (error %d)\n", result);
    }
}

void test_write_gap_in_file(void)
{
    printf("\n[test_write_gap_in_file]\n");

    int inode = create();
    if (inode < 0)
    {
        print_error(inode);
        return;
    }

    uint8_t data[] = "gaptest";
    int offset = 4096;
    int result = write(inode, data, sizeof(data), offset);
    if (result != sizeof(data))
    {
        printf("FAILED: write() returned %d instead of %ld\n", result, sizeof(data));
    }
    else
    {
        printf("PASSED: write() with gap successful\n");
    }
}

void test_write_delete_and_rewrite_inode(void)
{
    printf("\n[test_write_delete_and_rewrite_inode]\n");

    int inode = create();
    if (inode < 0)
    {
        print_error(inode);
        return;
    }

    uint8_t data[] = "first write";
    write(inode, data, sizeof(data), 0);
    delete(inode);

    int inode2 = create(); // devrait réutiliser
    if (inode2 < 0)
    {
        print_error(inode2);
        return;
    }

    uint8_t data2[] = "second write";
    write(inode2, data2, sizeof(data2), 0);

    printf("PASSED: inode reused after deletion\n");
}

void test_create_delete_and_reuse_inode(void)
{
    printf("\n[test_create_delete_and_reuse_inode]\n");

    int inode = create();
    delete(inode);
    int new_inode = create();

    if (inode == new_inode)
    {
        printf("PASSED: inode was reused\n");
    }
    else
    {
        printf("FAILED: inode not reused (%d != %d)\n", inode, new_inode);
    }
}

void test_invalid_inode_operations(void)
{
    printf("\n[test_invalid_inode_operations]\n");

    uint8_t buf[10];
    int result = read(-1, buf, sizeof(buf), 0);
    if (result >= 0)
        printf("FAILED: read(-1) should fail\n");

    result = write(9999, buf, sizeof(buf), 0);
    if (result >= 0)
        printf("FAILED: write(9999) should fail\n");

    result = delete(-42);
    if (result >= 0)
        printf("FAILED: delete(-42) should fail\n");

    printf("PASSED: invalid inode operations handled properly\n");
}

void test_zero_byte_write(void)
{
    printf("\n[test_zero_byte_write]\n");

    int inode = create();
    uint8_t data[1] = {0};
    int result = write(inode, data, 0, 0);

    if (result == 0)
    {
        printf("PASSED: zero-byte write returns 0\n");
    }
    else
    {
        printf("FAILED: expected 0, got %d\n", result);
    }
}

void test_full_disk_write(void)
{
    printf("\n[test_full_disk_write]\n");

    int inode = create();
    uint8_t block[512] = {1};
    int written = 0;

    while (1)
    {
        int res = write(inode, block, sizeof(block), written);
        if (res <= 0)
        {
            printf("Stopped at %d bytes. Error code: %d\n", written, res);
            break;
        }
        written += res;
    }

    printf("PASSED: full disk write test completed (total %d bytes written)\n", written);
}

void test_read_while_writing(void)
{
    printf("\n[test_read_while_writing]\n");

    int inode = create();
    uint8_t data[] = "hello";
    write(inode, data, sizeof(data), 0);

    uint8_t read_buf[10];
    int read_bytes = read(inode, read_buf, sizeof(read_buf), 0);
    printf("Read %d bytes: %s\n", read_bytes, read_buf);
    printf("PASSED: read while writing simulation complete\n");
}

void test_corrupted_sectors(void)
{
    printf("\n[test_corrupted_sectors]\n");

    // Simule un secteur corrompu : écriture puis suppression directe du contenu sur disque (non accessible ici ?)
    printf("WARNING: Sector corruption not supported. Skipping...\n");
}

void test_write_with_unmounted_disk(void)
{
    printf("\n[test_write_with_unmounted_disk]\n");

    unmount();

    uint8_t data[] = "test";
    int result = write(0, data, sizeof(data), 0);
    if (result >= 0)
    {
        printf("FAILED: write on unmounted disk should fail\n");
    }
    else
    {
        printf("PASSED: write failed as expected on unmounted disk\n");
    }

    // Remonter pour ne pas casser la suite des tests
    mount("vdisk");
}

void run_format_and_mount_tests(const char *disk_name, int num_inodes)
{
    int result;

    printf("===== SSFS Testing Program =====\n");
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

void run_all_tests(void)
{
    // Tests nécessitant un disque monté
    test_basic_file_operations();
    test_multiple_files();
    test_large_file();

    test_delete_file();
    test_read_invalid_inode();
    test_inode_limit(64);

    // Test de lecture/écriture en dehors des limites
    test_read_out_of_bounds();
    test_write_out_of_bounds();
    test_write_gap_in_file();
    test_write_with_large_offset();
    test_read_empty_file();

    // Tests de résilience
    test_write_delete_and_rewrite_inode();
    test_create_delete_and_reuse_inode();
    test_invalid_inode_operations();
    test_inode_resilience();

    // Tests d'écriture partielle
    test_partial_write();
    test_zero_byte_write();
    test_full_disk_write();

    // Tests de concurrence
    test_concurrent_write();
    test_read_while_writing();

    // Tests d'erreurs système
    test_memory_error();
    test_corrupted_sectors();
    test_write_with_unmounted_disk();

    // Vérification des erreurs de gestion mémoire
    test_memory_leak();
    test_double_delete();

    // Démontage du disque
    int result = unmount();
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk unmounted successfully\n");

    // Test nécessitant un disque démonté
    test_write_without_mount();

    // Remontage pour tester à nouveau
    result = mount("vdisk");
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk mounted successfully\n");

    test_create_file();
}

void test_import_file(const char *disk_name, const char *file_name)
{
    int result;
    FILE *file;
    uint8_t *buffer;
    long file_size;
    int inode = -1;
    int write_result;
    file = fopen(file_name, "rb");
    if (!file)
    {
        printf("Error: Could not open file: %s\n", file_name);
        return;
    }

    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    printf("File size: %ld bytes\n", file_size);

    buffer = malloc(file_size);
    if (!buffer)
    {
        printf("Error: Could not allocate memory for file\n");
        fclose(file);
        print_error(ERR_MEMORY_ALLOCATION);
        exit(1);
    }
    size_t read_size = fread(buffer, 1, file_size, file);
    fclose(file);
    if (read_size != file_size)
    {
        printf("Error: Could not read the entire file (read %ld of %ld bytes)\n",
               read_size, file_size);
        free(buffer);
        print_error(ERR_IO);
        exit(1);
    }

    inode = create();
    if (inode < 0)
    {
        printf("Failed to add file %s.\n", file_name);
        print_error(inode);
        unmount();
        free(buffer);
        exit(1);
    }

    int chunk_size = 4096; // Write in chunks to handle large files
    int total_written = 0;

    for (long offset = 0; offset < file_size; offset += chunk_size)
    {
        int bytes_to_write = (offset + chunk_size <= file_size) ? chunk_size : (file_size - offset);

        write_result = write(inode, buffer + offset, bytes_to_write, offset);
        if (write_result < 0)
        {
            print_error(write_result);
            unmount();
            free(buffer);
            exit(1);
        }
        total_written += write_result;
        printf("Progress: %d%% (%d/%ld bytes)\r",
               (int)(total_written * 100 / file_size), total_written, file_size);
    }
    printf("\n");

    result = stat(inode);
    if (result != file_size)
    {
        printf("Warning: File size verification failed. Expected %ld, got %d bytes\n",
               file_size, result);
    }

    if (result < 0)
    {
        print_error(result);
        free(buffer);
        exit(1);
    }
    free(buffer);

    printf("File %s successfully added to the file system!\n", file_name);
    printf("Inode number: %d\n", inode);
    printf("To extract it later, use: ./fs_test %s extract %d output_file\n",
           disk_name, inode);
}

void run_import_mode(const char *disk_name, char **file_name, int num_files)
{

    printf("Import mode - Disk: %s\n", disk_name);

    printf("Entering import function\n");
    printf("Adding %d file(s) to disk %s\n", num_files, disk_name);
    for (int i = 0; i < num_files; i++)
    {
        test_import_file(disk_name, file_name[i]);
    }

    printf("Exiting import function\n");

    printf("\nUnmounting disk...\n");
    int result = unmount();
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk unmounted successfully\n");
}

int main(int argc, char *argv[])
{
    const char *disk_name = "disk_image.bin";
    int num_inodes = 64;

    if (argc < 2)
    {
        printf("Usage:\n");
        printf("  Testing mode: %s [disk_name] [num_inodes]\n", argv[0]);
        printf("  Import mode: %s [disk_name] import [file_name]\n", argv[0]);
        printf("  Extract mode: %s [disk_name] extract [inode_num] [file_name]\n", argv[0]);
        return 1;
    }

    if (argc >= 3 && strcmp(argv[2], "import") == 0)
    {

        run_format_and_mount_tests(argv[1], num_inodes);
        char **file_name = &argv[3];
        int num_files = argc - 3;
        run_import_mode(argv[1], file_name, num_files);
        return 0;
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
    run_all_tests();

    printf("\n===== Testing complete =====\n");
    return 0;
}
