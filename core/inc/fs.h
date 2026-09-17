#pragma once
#include "types.h"
#include "dbus.h"

#define FS_NAME_MAX    16
#define NAME_MAX       255
#define FS_MAX_DRIVERS 8

#define FT_UNKNOWN  0
#define FT_FILE     1
#define FT_DIR      2
#define FT_CHARDEV  3
#define FT_BLOCKDEV 4

typedef struct fs fs_t;

typedef struct dir_entry {
    char     name[NAME_MAX + 1];
    uint64_t ino;
    uint32_t size;
    uint8_t  type;
} dir_entry_t;

typedef struct file {
    fs_t*    fs;
    uint64_t ino;
    uint64_t pos;
    uint32_t size;
    uint8_t  type;
} file_t;

typedef struct fs_ops {
    int (*resolve)(fs_t* fs, const char* path, dir_entry_t* out);
    int (*open)(fs_t* fs, const char* path, file_t* out);
    int (*read)(fs_t* fs, file_t* file, void* buf, uint32_t n);
    int (*read_dir)(fs_t* fs, const char* path, dir_entry_t* ents, uint32_t max);
} fs_ops_t;

struct fs {
    char           name[FS_NAME_MAX + 1];
    block_device_t* part;
    fs_ops_t       ops;
    void*          priv;
};

typedef int (*fs_mount_fn)(fs_t* fs, block_device_t* part);

int fs_driver_register(const char* name, fs_mount_fn mount_fn);
int fs_mount(const char* name, block_device_t* part, fs_t* out);
int fs_read_blocks(fs_t* fs, uint64_t sector, uint32_t count, void* buf);
int fs_read_bytes(fs_t* fs, uint64_t off, void* buf, uint32_t n);