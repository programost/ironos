#pragma once
#include "types.h"

typedef struct {
    uint8_t  bootable;
    uint8_t  chs_start[3];
    uint8_t  type;
    uint8_t  chs_end[3];
    uint32_t start_lba;
    uint32_t num_sectors;
} __attribute__((packed)) mbr_entry_t;

void part_probe(void);