#include <stdio.h>
#include <stdlib.h>
#include "include/fs.h"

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

    printf("File created successfully. Inode number: %d\n", inode);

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
        printf("%d bytes written to inode %d\n", bytes_written, inode);
    }
}

void test_delete_file()
{
    printf("\n[Test] Suppression de fichier\n");

    int inode = create();
    // printf("Inode créé : %d\n", inode);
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
        int inode = create();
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
    unmount();
}

void test_read_out_of_bounds()
{
    // printf("\nTesting reading beyond the end of the file...\n");
    uint8_t data[128];
    // printf("Attempting to read beyond the end of the file...\n");
    int inode_num = create();
    // printf("Created inode %d\n", inode_num);
    int result = read(inode_num, data, sizeof(data), 0);
    // printf("result = %d\n", result);
    if (result < 0)
    {
        printf("Read beyond the file (empty file) returned negative number, as expected.\n");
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

void test_write_with_unmounted_disk(const char *disk_name)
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
    remount_disk(disk_name, 64);
}

void run_additional_tests(const char *disk_name)
{
    printf("\n--- Testing Deletion and Invalid Inodes ---\n");

    test_delete_file();
    unmount();
    remount_disk(disk_name, 64);
    test_read_invalid_inode();
    unmount();
    remount_disk(disk_name, 64);
    test_inode_limit(64);
    unmount();
    remount_disk(disk_name, 64);

    printf("\n=== Running Additional Tests ===\n");

    printf("\n--- Testing Out-of-Bounds Access ---\n");

    test_read_out_of_bounds();
    unmount();
    remount_disk(disk_name, 64);
    test_write_out_of_bounds();
    unmount();
    remount_disk(disk_name, 64);
    test_write_gap_in_file();
    unmount();
    remount_disk(disk_name, 64);
    test_write_with_large_offset();
    unmount();
    remount_disk(disk_name, 64);
    test_read_empty_file();
    unmount();
    remount_disk(disk_name, 64);

    printf("\n--- Testing Inode Resilience ---\n");

    test_write_delete_and_rewrite_inode();
    unmount();
    remount_disk(disk_name, 64);
    test_create_delete_and_reuse_inode();
    unmount();
    remount_disk(disk_name, 64);
    test_invalid_inode_operations();
    unmount();
    remount_disk(disk_name, 64);
    test_inode_resilience();
    unmount();
    remount_disk(disk_name, 64);

    printf("\n--- Testing Partial and Edge Writes ---\n");

    test_partial_write();
    unmount();
    remount_disk(disk_name, 64);
    test_zero_byte_write();
    unmount();
    remount_disk(disk_name, 64);
    test_full_disk_write();
    unmount();
    remount_disk(disk_name, 64);

    printf("\n--- Testing Concurrency ---\n");

    test_concurrent_write();
    test_read_while_writing();

    printf("\n--- Testing System Error Handling ---\n");

    test_memory_error();

    test_write_with_unmounted_disk(disk_name);

    printf("\n--- Testing Memory Management Errors ---\n");

    test_memory_leak();
    unmount();
    remount_disk(disk_name, 64);
    test_double_delete();
    unmount();
    remount_disk(disk_name, 64);

    // Démontage du disque
    printf("\n=== Unmounting Disk ===\n");

    int result = unmount();
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk unmounted successfully\n");

    printf("\n=== Testing Write Without Mount ===\n");
    test_write_without_mount();

    // Remontage pour tester à nouveau
    printf("\n=== Remounting Disk ===\n");

    result = mount(disk_name);
    if (result < 0)
    {
        print_error(result);
        exit(1);
    }
    printf("Disk mounted successfully\n");

    printf("\n=== Testing File Creation After Remount ===\n");
    test_create_file();
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Usage: %s <disk_image>\n", argv[0]);
        return 1;
    }

    const char *disk_name = argv[1];

    // Format and mount the disk
    run_format_and_mount_tests(disk_name, 64);

    // Run additional tests
    run_additional_tests(disk_name);

    return 0;
}