/* tests/stubs/stubs.c — куча и RamFS для автономных хостовых тестов.
 *
 * Тесты poscc/pkg линкуются с этим файлом вместо fs/ramfs.c и hal/hal_mem.c
 * из основного дерева proshivkaOS. Поведение достаточное для проверки
 * компилятора и пакетного менеджера, без диска и постоянного хранения.
 */
#include "hal.h"
#include "ramfs.h"

#include <stdlib.h>
#include <string.h>

/* ---------------- Куча ---------------- */

#define TEST_HEAP_SIZE (8u * 1024u * 1024u)

static uint8_t g_heap[TEST_HEAP_SIZE];
static size_t  g_heap_used;

void hal_mem_init(void) {
    memset(g_heap, 0, sizeof(g_heap));
    g_heap_used = 0;
}

void *hal_mem_alloc(size_t size) {
    if (size == 0) size = 1;
    size = (size + 15u) & ~(size_t)15u;
    if (g_heap_used + size > sizeof(g_heap)) hal_panic("test heap exhausted");
    void *p = g_heap + g_heap_used;
    g_heap_used += size;
    return p;
}

void hal_mem_free(void *ptr) {
    (void)ptr; /* тесты не проверяют повторное использование памяти */
}

size_t hal_mem_used(void) { return g_heap_used; }
size_t hal_mem_total(void) { return sizeof(g_heap); }

/* ---------------- RamFS ---------------- */

static ramfs_file_t g_entries[RAMFS_MAX_ENTRIES];

static void copy_str(char *dst, const char *src, size_t max) {
    size_t i = 0;
    if (!dst || max == 0) return;
    while (src && src[i] && i < max - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void normalize_path(const char *in, char *out, size_t max) {
    size_t n = 0;
    if (!in || !in[0]) {
        copy_str(out, "/", max);
        return;
    }
    if (in[0] != '/' && n < max - 1) out[n++] = '/';
    for (size_t i = 0; in[i] && n < max - 1; i++) out[n++] = in[i];
    while (n > 1 && out[n - 1] == '/' && n < max) n--;
    out[n] = '\0';
}

static void set_name(ramfs_file_t *e, const char *path) {
    const char *last = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/' && p[1]) last = p + 1;
    }
    copy_str(e->name, last, sizeof(e->name));
}

static ramfs_file_t *find_slot(const char *path) {
    char norm[RAMFS_MAX_PATH_LEN];
    normalize_path(path, norm, sizeof(norm));
    for (size_t i = 0; i < RAMFS_MAX_ENTRIES; i++) {
        if (g_entries[i].used && strcmp(g_entries[i].path, norm) == 0)
            return &g_entries[i];
    }
    return NULL;
}

static ramfs_file_t *alloc_slot(const char *path, int is_dir) {
    char norm[RAMFS_MAX_PATH_LEN];
    normalize_path(path, norm, sizeof(norm));
    for (size_t i = 0; i < RAMFS_MAX_ENTRIES; i++) {
        if (g_entries[i].used) continue;
        memset(&g_entries[i], 0, sizeof(g_entries[i]));
        copy_str(g_entries[i].path, norm, sizeof(g_entries[i].path));
        set_name(&g_entries[i], norm);
        g_entries[i].is_dir = is_dir;
        g_entries[i].used = 1;
        return &g_entries[i];
    }
    return NULL;
}

static int dir_has_children(const char *path) {
    size_t n = strlen(path);
    for (size_t i = 0; i < RAMFS_MAX_ENTRIES; i++) {
        if (!g_entries[i].used || strcmp(g_entries[i].path, path) == 0) continue;
        if (strncmp(g_entries[i].path, path, n) == 0 &&
            (path[n - 1] == '/' || g_entries[i].path[n] == '/')) {
            return 1;
        }
    }
    return 0;
}

void ramfs_init(void) {
    memset(g_entries, 0, sizeof(g_entries));
    alloc_slot("/", 1);
}

int ramfs_touch(const char *path) {
    if (!path || !path[0]) return -1;
    if (find_slot(path)) return 0;
    return alloc_slot(path, 0) ? 0 : -1;
}

int ramfs_mkdir(const char *path) {
    if (!path || !path[0]) return -1;
    if (find_slot(path)) return 0;
    return alloc_slot(path, 1) ? 0 : -1;
}

int ramfs_rm(const char *path) {
    char norm[RAMFS_MAX_PATH_LEN];
    normalize_path(path, norm, sizeof(norm));
    if (strcmp(norm, "/") == 0) return -1;
    ramfs_file_t *e = find_slot(norm);
    if (!e) return -1;
    if (e->is_dir && dir_has_children(norm)) return -2;
    free(e->data);
    memset(e, 0, sizeof(*e));
    return 0;
}

int ramfs_rename(const char *old_path, const char *new_path) {
    char norm[RAMFS_MAX_PATH_LEN];
    normalize_path(new_path, norm, sizeof(norm));
    if (strcmp(norm, "/") == 0 || find_slot(new_path)) return -1;
    ramfs_file_t *e = find_slot(old_path);
    if (!e) return -1;
    copy_str(e->path, norm, sizeof(e->path));
    set_name(e, norm);
    return 0;
}

int ramfs_write(const char *path, const char *data, size_t len) {
    ramfs_file_t *e = find_slot(path);
    if (!e || e->is_dir) return -1;
    if (len > RAMFS_MAX_FILE_SIZE) return -2;
    if (len > 0) {
        uint8_t *buf = (uint8_t *)realloc(e->data, len);
        if (!buf) return -2;
        e->data = buf;
        memcpy(e->data, data, len);
    } else {
        free(e->data);
        e->data = NULL;
    }
    e->size = len;
    return 0;
}

long ramfs_read(const char *path, size_t off, void *buf, size_t len) {
    ramfs_file_t *e = find_slot(path);
    if (!e || e->is_dir) return -1;
    if (off >= e->size) return 0;
    size_t n = e->size - off;
    if (n > len) n = len;
    memcpy(buf, e->data + off, n);
    return (long)n;
}

const ramfs_file_t *ramfs_lookup(const char *path) {
    return find_slot(path);
}

int ramfs_is_dir(const char *path) {
    const ramfs_file_t *e = find_slot(path);
    return e && e->is_dir;
}

size_t ramfs_list_dir(const char *dir_path, const ramfs_file_t **out, size_t max) {
    char dir[RAMFS_MAX_PATH_LEN];
    normalize_path(dir_path, dir, sizeof(dir));
    size_t n = 0;
    size_t dlen = strlen(dir);
    for (size_t i = 0; i < RAMFS_MAX_ENTRIES && n < max; i++) {
        if (!g_entries[i].used) continue;
        if (strcmp(g_entries[i].path, dir) == 0) continue;
        if (strcmp(dir, "/") == 0) {
            if (g_entries[i].path[0] != '/' || !g_entries[i].path[1]) continue;
            if (strchr(g_entries[i].path + 1, '/')) continue;
        } else {
            if (strncmp(g_entries[i].path, dir, dlen) != 0) continue;
            if (g_entries[i].path[dlen] != '/') continue;
            if (strchr(g_entries[i].path + dlen + 1, '/')) continue;
        }
        out[n++] = &g_entries[i];
    }
    return n;
}

void ramfs_space(uint32_t *free_bytes, uint32_t *total_bytes) {
    if (free_bytes) *free_bytes = 0;
    if (total_bytes) *total_bytes = 0;
}
