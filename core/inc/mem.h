#pragma once
#include "types.h"

#define PAGE_SIZE 4096

#define PTE_P 0x1
#define PTE_W 0x2
#define PTE_U 0x4

void     mem_init(uint32_t total_kb);
uint32_t pmm_alloc_page(void);
void     pmm_free_page(uint32_t phys);
int      paging_map_frame(uint32_t virt, uint32_t phys, uint8_t flags);
uint32_t paging_alloc_page(uint32_t virt, uint8_t flags);
void     paging_unmap(uint32_t virt);