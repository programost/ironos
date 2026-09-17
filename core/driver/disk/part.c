#include "inc/part.h"
#include "inc/dbus.h"
#include "inc/errors.h"
#include "inc/klog.h"
#include "inc/kstr.h"
#include "inc/asmfunc.h"
#include "inc/vga.h"

#define MBR_SIG    0xAA55
#define PART_MAX   8
#define TYPE_EBR   0x05
#define TYPE_GPT   0xEE
#define TYPE_EBR_H 0x0F

typedef struct {
    uint8_t  code[446];
    mbr_entry_t entries[4];
    uint16_t sig;
} __attribute__((packed)) mbr_t;

typedef struct {
    block_device_t dev;
    block_device_t* parent;
    uint64_t offset;
} part_device_t;

static part_device_t parts[PART_MAX];
static unsigned nparts = 0;

static int part_read(block_device_t* dev, uint64_t lba, uint32_t count, void* buf) {
    part_device_t* p = (part_device_t*)dev->priv;
    return p->parent->read(p->parent, p->offset + lba, count, buf);
}

static int part_write(block_device_t* dev, uint64_t lba, uint32_t count, const void* buf) {
    part_device_t* p = (part_device_t*)dev->priv;
    return p->parent->write(p->parent, p->offset + lba, count, buf);
}

static void part_register(block_device_t* parent, const mbr_entry_t* e, int idx) {
    if (nparts >= PART_MAX) return;

    uint8_t t = e->type;
    if (t == 0) return;
    if (t == TYPE_GPT) {
        kprintf("    GPT disk %s detected (partition layer not yet implemented)\n", parent->name);
        return;
    }
    if (t == TYPE_EBR || t == TYPE_EBR_H) {
        kprintf("    %s: extended partition ignored\n", parent->name);
        return;
    }

    part_device_t* p = &parts[nparts];
    k_memset(p, 0, sizeof(*p));
    p->parent = parent;
    p->offset = e->start_lba;

    /* name: parent name + digit */
    k_strncpy(p->dev.name, parent->name, 20);
    unsigned nlen = k_strlen(p->dev.name);
    if (nlen < sizeof(p->dev.name) - 1)
        p->dev.name[nlen] = (char)('1' + idx);

    p->dev.total_sectors = e->num_sectors;
    p->dev.sector_size   = 512;
    p->dev.type          = DEV_TYPE_PART;
    p->dev.read          = part_read;
    p->dev.write         = part_write;
    p->dev.priv          = p;

    if (p->dev.total_sectors)
        dbus_register(&p->dev);

    nparts++;
}

static void part_scan_device(block_device_t* dev) {
    mbr_t mbr;
    if (dbus_read(dev, 0, 1, &mbr) != ERR_OK) return;

    if (mbr.sig == MBR_SIG) {
        for (int i = 0; i < 4; i++)
            part_register(dev, &mbr.entries[i], i);
    } else {
        kprintf("    %s: no MBR signature\n", dev->name);
    }
}

void part_probe(void) {
    nparts = 0;
    for (size_t i = 0; i < dbus_count(); i++) {
        block_device_t* dev = dbus_get(i);
        if (dev && (dev->type == DEV_TYPE_ATA || dev->type == DEV_TYPE_SATA))
            part_scan_device(dev);
    }
}