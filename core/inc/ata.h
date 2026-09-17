#pragma once
#include "types.h"

#define ATA_PRIMARY_BASE     0x1F0
#define ATA_SECONDARY_BASE   0x170
#define ATA_PRIMARY_CTRL     0x3F6
#define ATA_SECONDARY_CTRL   0x376

#define ATA_BUS_PRIMARY      0
#define ATA_BUS_SECONDARY    1
#define ATA_DRIVE_MASTER     0
#define ATA_DRIVE_SLAVE      1

#define ATA_CMD_READ_PIO        0x20
#define ATA_CMD_READ_PIO_LBA48  0x24
#define ATA_CMD_WRITE_PIO       0x30
#define ATA_CMD_WRITE_PIO_LBA48 0x34
#define ATA_CMD_IDENTIFY        0xEC
#define ATA_CMD_FLUSH_CACHE     0xE7
#define ATA_CMD_FLUSH_CACHE_EXT 0xEA

#define ATA_SR_BSY  0x80
#define ATA_SR_DRDY 0x40
#define ATA_SR_DF   0x20
#define ATA_SR_DSC  0x10
#define ATA_SR_DRQ  0x08
#define ATA_SR_ERR  0x01

typedef struct {
    uint16_t base;
    uint16_t ctrl;
    uint8_t  irq;
} ata_channel_t;

typedef struct {
    uint8_t bus;
    uint8_t drive;
} ata_priv_t;

void ata_init(void);