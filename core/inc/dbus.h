#pragma once
#include "types.h"

#define DBUS_MAX_DEVICES 16

#define DEV_TYPE_ATA   1
#define DEV_TYPE_ATAPI 2
#define DEV_TYPE_SATA  3
#define DEV_TYPE_PART  4
#define DEV_TYPE_NVME  5

typedef struct block_device {
    char     name[24];
    char     model[48];
    uint64_t total_sectors;
    uint32_t sector_size;
    uint8_t  type;
    uint8_t  bus;
    uint8_t  id;
    uint8_t  present;

    int (*read)(struct block_device* dev, uint64_t lba, uint32_t count, void* buf);
    int (*write)(struct block_device* dev, uint64_t lba, uint32_t count, const void* buf);
    int (*flush)(struct block_device* dev);
    void* priv;
} block_device_t;

void dbus_init(void);
int  dbus_probe(void);
int  dbus_register(block_device_t* dev);
block_device_t* dbus_get(size_t index);
size_t dbus_count(void);
int  dbus_read(block_device_t* dev, uint64_t lba, uint32_t count, void* buf);
int  dbus_write(block_device_t* dev, uint64_t lba, uint32_t count, const void* buf);
