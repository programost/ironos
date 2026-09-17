#include "inc/dbus.h"
#include "inc/ata.h"
#include "inc/errors.h"
#include "inc/klog.h"

static block_device_t devices[DBUS_MAX_DEVICES];
static size_t ndev = 0;

void dbus_init(void) {
    ndev = 0;
    for (unsigned i = 0; i < DBUS_MAX_DEVICES; i++)
        devices[i].present = 0;
}

int dbus_probe(void) {
    ata_init();
    return (int)ndev;
}

int dbus_register(block_device_t* dev) {
    if (!dev || ndev >= DBUS_MAX_DEVICES) return ERR_BUSY;
    devices[ndev] = *dev;
    devices[ndev].id = (uint8_t)ndev;
    devices[ndev].present = 1;
    ndev++;
    return ERR_OK;
}

block_device_t* dbus_get(size_t index) {
    if (index >= ndev || !devices[index].present) return NULL;
    return &devices[index];
}

size_t dbus_count(void) { return ndev; }

int dbus_read(block_device_t* dev, uint64_t lba, uint32_t count, void* buf) {
    if (!dev || !dev->present || !dev->read) return ERR_NODEV;
    if (count == 0) return ERR_OK;
    if (lba > dev->total_sectors) return ERR_RANGE;
    if (count > dev->total_sectors - lba) return ERR_RANGE;
    return dev->read(dev, lba, count, buf);
}

int dbus_write(block_device_t* dev, uint64_t lba, uint32_t count, const void* buf) {
    if (!dev || !dev->present || !dev->write) return ERR_NODEV;
    if (count == 0) return ERR_OK;
    if (lba > dev->total_sectors) return ERR_RANGE;
    if (count > dev->total_sectors - lba) return ERR_RANGE;
    return dev->write(dev, lba, count, buf);
}