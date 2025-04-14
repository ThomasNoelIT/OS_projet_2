#include <stdio.h>
#include "fs_api.h"

void fs_create(const char *name) {
    printf("fs_create: %s\n", name);
}

void fs_read(const char *name) {
    printf("fs_read: %s\n", name);
}

void fs_write(const char *name) {
    printf("fs_write: %s\n", name);
}
