#include "inc/ata.h"
#include "inc/dbus.h"
#include "inc/errors.h"
#include "inc/klog.h"
#include "inc/kstr.h"
#include "inc/asmfunc.h"
#include "inc/vga.h"

#define ATA_TIMEOUT 0x200000

static ata_channel_t channels[2] = {
    { 0x1F0, 0x3F6, 14 },
    { 0x170, 0x376, 15 },
};

static void ata_delay400(uint16_t base) {
    inb(base + 7); inb(base + 7); inb(base + 7); inb(base + 7);
}

static int ata_poll_busy(uint16_t base) {
    uint32_t t = ATA_TIMEOUT;
    while ((inb(base + 7) & ATA_SR_BSY) && t--);
    return (inb(base + 7) & ATA_SR_BSY) ? ERR_TIMEOUT : ERR_OK;
}

static int ata_wait_drq(uint16_t base) {
    uint32_t t = ATA_TIMEOUT;
    uint8_t st;
    for (;;) {
        st = inb(base + 7);
        if (!(st & ATA_SR_BSY) && (st & ATA_SR_DRQ)) return ERR_OK;
        if (st & (ATA_SR_ERR | ATA_SR_DF)) return ERR_IO;
        if (t-- == 0) return ERR_TIMEOUT;
    }
}

static int ata_pio_read(uint16_t base, uint8_t drive, uint64_t lba,
                        uint32_t count, uint8_t* buf) {
    int lba48 = (lba >> 28) != 0;

    if (lba48) {
        outb(base + 2, 0);
        outb(base + 3, (uint8_t)(lba >> 24));
        outb(base + 4, 0);
        outb(base + 5, 0);
        outb(base + 2, (uint8_t)count);
        outb(base + 3, (uint8_t)lba);
        outb(base + 4, (uint8_t)(lba >> 8));
        outb(base + 5, (uint8_t)(lba >> 16));
        outb(base + 6, (uint8_t)(0x40 | (drive << 4)));
        outb(base + 7, ATA_CMD_READ_PIO_LBA48);
    } else {
        outb(base + 6, (uint8_t)(0xE0 | (drive << 4) | ((lba >> 24) & 0x0F)));
        outb(base + 2, (uint8_t)count);
        outb(base + 3, (uint8_t)lba);
        outb(base + 4, (uint8_t)(lba >> 8));
        outb(base + 5, (uint8_t)(lba >> 16));
        outb(base + 7, ATA_CMD_READ_PIO);
    }

    for (uint32_t i = 0; i < count; i++) {
        int rc = ata_wait_drq(base);
        if (rc) return rc;
        insw(base, buf, 256);
        buf += 512;
    }

    if (ata_poll_busy(base)) return ERR_TIMEOUT;
    return (inb(base + 7) & (ATA_SR_ERR | ATA_SR_DF)) ? ERR_IO : ERR_OK;
}

static int ata_pio_write(uint16_t base, uint8_t drive, uint64_t lba,
                         uint32_t count, const uint8_t* buf) {
    int lba48 = (lba >> 28) != 0;

    if (lba48) {
        outb(base + 2, 0);
        outb(base + 3, (uint8_t)(lba >> 24));
        outb(base + 4, 0);
        outb(base + 5, 0);
        outb(base + 2, (uint8_t)count);
        outb(base + 3, (uint8_t)lba);
        outb(base + 4, (uint8_t)(lba >> 8));
        outb(base + 5, (uint8_t)(lba >> 16));
        outb(base + 6, (uint8_t)(0x40 | (drive << 4)));
        outb(base + 7, ATA_CMD_WRITE_PIO_LBA48);
    } else {
        outb(base + 6, (uint8_t)(0xE0 | (drive << 4) | ((lba >> 24) & 0x0F)));
        outb(base + 2, (uint8_t)count);
        outb(base + 3, (uint8_t)lba);
        outb(base + 4, (uint8_t)(lba >> 8));
        outb(base + 5, (uint8_t)(lba >> 16));
        outb(base + 7, ATA_CMD_WRITE_PIO);
    }

    for (uint32_t i = 0; i < count; i++) {
        int rc = ata_wait_drq(base);
        if (rc) return rc;
        outsw(base, buf, 256);
        buf += 512;
    }

    if (ata_poll_busy(base)) return ERR_TIMEOUT;
    return (inb(base + 7) & (ATA_SR_ERR | ATA_SR_DF)) ? ERR_IO : ERR_OK;
}

static int ata_blk_read(block_device_t* dev, uint64_t lba,
                        uint32_t count, void* buf) {
    ata_priv_t* p = (ata_priv_t*)dev->priv;
    uint8_t* out = (uint8_t*)buf;
    while (count) {
        int is48 = (lba >> 28) != 0;
        uint32_t chunk = is48 ? 255u : 256u;
        if (chunk > count) chunk = count;
        int rc = ata_pio_read(channels[p->bus].base, p->drive,
                              lba, chunk, out);
        if (rc) return rc;
        lba += chunk;
        out += (uint32_t)chunk * 512u;
        count -= chunk;
    }
    return ERR_OK;
}

static int ata_blk_write(block_device_t* dev, uint64_t lba,
                         uint32_t count, const void* buf) {
    ata_priv_t* p = (ata_priv_t*)dev->priv;
    const uint8_t* in = (const uint8_t*)buf;
    while (count) {
        int is48 = (lba >> 28) != 0;
        uint32_t chunk = is48 ? 255u : 256u;
        if (chunk > count) chunk = count;
        int rc = ata_pio_write(channels[p->bus].base, p->drive,
                               lba, chunk, in);
        if (rc) return rc;
        lba += chunk;
        in += (uint32_t)chunk * 512u;
        count -= chunk;
    }
    return ERR_OK;
}

static int ata_blk_flush(block_device_t* dev) {
    ata_priv_t* p = (ata_priv_t*)dev->priv;
    uint16_t base = channels[p->bus].base;
    outb(base + 6, (uint8_t)(0x40 | (p->drive << 4)));
    outb(base + 7, ATA_CMD_FLUSH_CACHE);
    return ata_poll_busy(base) ? ERR_TIMEOUT : ERR_OK;
}

static int ata_identify(uint8_t bus, uint8_t drive, uint16_t* buf) {
    uint16_t base = channels[bus].base;

    for (int attempt = 0; attempt < 3; attempt++) {
        outb(base + 6, (uint8_t)(0xA0 | (drive << 4)));
        ata_delay400(base);

        uint8_t st = inb(base + 7);
        if (st == 0x00 || st == 0xFF) return ERR_NODEV;

        outb(base + 2, 0); outb(base + 3, 0);
        outb(base + 4, 0); outb(base + 5, 0);
        outb(base + 7, ATA_CMD_IDENTIFY);

        if (ata_poll_busy(base)) continue;
        st = inb(base + 7);
        if (st & ATA_SR_ERR) continue;

        if (ata_wait_drq(base)) return ERR_IO;
        for (int i = 0; i < 256; i++) buf[i] = inw(base);
        return ERR_OK;
    }
    return ERR_NODEV;
}

static void k_copy_model(block_device_t* dev, const uint16_t* id) {
    unsigned idx = 0;
    for (int i = 27; i <= 46; i++) {
        if (idx < sizeof(dev->model) - 1) {
            dev->model[idx++] = (char)(id[i] >> 8);
            dev->model[idx++] = (char)(id[i] & 0xFF);
        }
    }
    dev->model[sizeof(dev->model) - 1] = '\0';
    while (idx > 0 && dev->model[idx - 1] == ' ')
        dev->model[--idx] = '\0';
}

void ata_init(void) {
    static uint16_t idbuf[256];
    static ata_priv_t privs[4];
    unsigned slot = 0;

    for (unsigned bus = 0; bus < 2; bus++) {
        for (unsigned drv = 0; drv < 2; drv++) {
            if (ata_identify(bus, drv, idbuf) != ERR_OK) continue;

            block_device_t d;
            k_memset(&d, 0, sizeof(d));

            d.type = DEV_TYPE_ATA;
            d.bus  = (uint8_t)bus;
            d.sector_size = 512;

            if (slot == 0) { d.name[0]='h'; d.name[1]='d'; d.name[2]='a'; }
            else if (slot == 1) { d.name[0]='h'; d.name[1]='d'; d.name[2]='b'; }
            else if (slot == 2) { d.name[0]='h'; d.name[1]='d'; d.name[2]='c'; }
            else                { d.name[0]='h'; d.name[1]='d'; d.name[2]='d'; }
            d.name[3] = '\0';

            privs[slot].bus  = (uint8_t)bus;
            privs[slot].drive = (uint8_t)drv;
            d.priv = &privs[slot];

            k_copy_model(&d, idbuf);

            uint64_t cap;
            if (idbuf[83] & (1 << 10)) {
                cap = ((uint64_t)idbuf[100])
                    | ((uint64_t)idbuf[101] << 16)
                    | ((uint64_t)idbuf[102] << 32)
                    | ((uint64_t)idbuf[103] << 48);
            } else {
                cap = ((uint64_t)idbuf[61] << 16) | (uint64_t)idbuf[60];
            }
            d.total_sectors = cap;

            d.read  = ata_blk_read;
            d.write = ata_blk_write;
            d.flush = ata_blk_flush;

            dbus_register(&d);

            kprintf("  ATA %s: %s (%d MB, ATA-%d%s)\n",
                    d.name, d.model,
                    (int)(cap / 2048),
                    (int)(idbuf[80] >> 8),
                    (idbuf[83] & (1 << 10)) ? ", LBA48" : "");
            slot++;
        }
    }

    if (slot == 0)
        kprintf("  ATA: no drives found\n");
}