/* tests/stubs/ramfs.h — минимальная RamFS для автономных хостовых тестов.
 *
 * Повторяет интерфейс fs/ramfs.h, который нужен app_runtime.c, но хранит
 * файлы в памяти процесса и не требует диска/постоянного хранения.
 */
#ifndef PROSHIVKAOS_TEST_RAMFS_H
#define PROSHIVKAOS_TEST_RAMFS_H

#include <stddef.h>
#include <stdint.h>

#define RAMFS_MAX_ENTRIES    512
#define RAMFS_MAX_NAME_LEN   256
#define RAMFS_MAX_PATH_LEN   256
#define RAMFS_MAX_FILE_SIZE  16384

typedef struct {
    char     path[RAMFS_MAX_PATH_LEN];
    char     name[RAMFS_MAX_NAME_LEN];
    int      is_dir;
    int      is_symlink;
    size_t   size;
    int      used;
    uint8_t *data;
} ramfs_file_t;

void ramfs_init(void);

int  ramfs_touch(const char *path);
int  ramfs_mkdir(const char *path);
int  ramfs_rm(const char *path);
int  ramfs_rename(const char *old_path, const char *new_path);
int  ramfs_write(const char *path, const char *data, size_t len);
long ramfs_read(const char *path, size_t off, void *buf, size_t len);

const ramfs_file_t *ramfs_lookup(const char *path);
int  ramfs_is_dir(const char *path);
size_t ramfs_list_dir(const char *dir_path, const ramfs_file_t **out, size_t max);
void ramfs_space(uint32_t *free_bytes, uint32_t *total_bytes);

#endif /* PROSHIVKAOS_TEST_RAMFS_H */
