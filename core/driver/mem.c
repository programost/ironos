#include "inc/mem.h"
#include "inc/vga.h"

extern char _kernel_end[];

#define IDENTITY_MB            32
#define MB                     1024 * 1024
#define IDENTITY_PTS           IDENTITY_MB / 4
#define PT_POOL                16
#define PMM_MAX_PAGES          IDENTITY_MB * MB / PAGE_SIZE

static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t page_tables[IDENTITY_PTS + PT_POOL][1024] __attribute__((aligned(4096)));

static uint32_t pt_inuse;
static uint8_t  pmm_bitmap[PMM_MAX_PAGES / 8];
static uint32_t mem_limit;

static inline uint32_t total_pages(void) {
    return mem_limit / PAGE_SIZE;
}

static inline void pmm_set(uint32_t i, int used) {
    if (used) pmm_bitmap[i >> 3] |= (1u << (i & 7));
    else      pmm_bitmap[i >> 3] &= ~(1u << (i & 7));
}

static inline int pmm_is_free(uint32_t i) {
    return !(pmm_bitmap[i >> 3] & (1u << (i & 7)));
}

static void pmm_init(void) {
    uint32_t pages = total_pages();
    uint32_t used  = (uint32_t)(uintptr_t)_kernel_end;
    used = (used + PAGE_SIZE - 1) / PAGE_SIZE;
    if (used > pages) used = pages;

    for (uint32_t i = 0; i < pages; i++)
        pmm_set(i, i < used);

    kprintf("  PMM: %u pages free of %u (kernel ends at %x)\n",
            pages - used, pages, (uint32_t)(uintptr_t)_kernel_end);
}

uint32_t pmm_alloc_page(void) {
    uint32_t pages = total_pages();
    for (uint32_t i = 0; i < pages; i++) {
        if (pmm_is_free(i)) {
            pmm_set(i, 1);
            return i * PAGE_SIZE;
        }
    }
    return 0;
}

void pmm_free_page(uint32_t phys) {
    uint32_t i = phys / PAGE_SIZE;
    if (i < total_pages()) pmm_set(i, 0);
}

static uint32_t pt_alloc(void) {
    for (uint32_t s = IDENTITY_PTS; s < IDENTITY_PTS + PT_POOL; s++) {
        if (!(pt_inuse & (1u << s))) {
            pt_inuse |= (1u << s);
            return s;
        }
    }
    return 0xFFFFFFFF;
}

int paging_map_frame(uint32_t virt, uint32_t phys, uint8_t flags) {
    uint32_t pdi = virt >> 22;

    if (!(page_directory[pdi] & PTE_P)) {
        uint32_t slot = pt_alloc();
        if (slot == 0xFFFFFFFF) return -1;
        for (int k = 0; k < 1024; k++)
            page_tables[slot][k] = 0;
        page_directory[pdi] = (uint32_t)(uintptr_t)&page_tables[slot] | PTE_P | PTE_W;
    }

    uint32_t *pt = (uint32_t *)(uintptr_t)(page_directory[pdi] & 0xFFFFF000);
    pt[(virt >> 12) & 0x3FF] = (phys & 0xFFFFF000) | (flags & ~PTE_P) | PTE_P;

    __asm__ volatile ("invlpg (%0)" :: "r"(virt));
    return 0;
}

uint32_t paging_alloc_page(uint32_t virt, uint8_t flags) {
    uint32_t phys = pmm_alloc_page();
    if (!phys) return 0;
    if (paging_map_frame(virt, phys, flags)) {
        pmm_free_page(phys);
        return 0;
    }
    return phys;
}

void paging_unmap(uint32_t virt) {
    uint32_t pdi = virt >> 22;
    if (!(page_directory[pdi] & PTE_P)) return;
    uint32_t *pt = (uint32_t *)(uintptr_t)(page_directory[pdi] & 0xFFFFF000);
    pt[(virt >> 12) & 0x3FF] = 0;
    __asm__ volatile ("invlpg (%0)" :: "r"(virt));
}

static void paging_enable(void) {
    __asm__ volatile ("mov %0, %%cr3" :: "r"((uint32_t)(uintptr_t)page_directory));
    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile ("mov %0, %%cr0" :: "r"(cr0));
    kprintf("  Paging enabled (identity %d MB, cr3=%x)\n",
            IDENTITY_MB, (uint32_t)(uintptr_t)page_directory);
}

void mem_init(uint32_t total_kb) {
    uint32_t bytes = total_kb * 1024;
    if (total_kb == 0 || bytes > IDENTITY_MB * MB)
        bytes = IDENTITY_MB * MB;
    mem_limit = bytes;

    /* link identity page tables into the page directory */
    for (uint32_t i = 0; i < IDENTITY_PTS; i++) {
        page_directory[i] = (uint32_t)(uintptr_t)&page_tables[i] | PTE_P | PTE_W;
        pt_inuse |= (1u << i);
    }
    for (uint32_t i = IDENTITY_PTS; i < 1024; i++)
        page_directory[i] = 0;

    /* identity map physical 0 .. IDENTITY_MB */
    for (uint32_t i = 0; i < IDENTITY_PTS; i++) {
        uint32_t *pt = page_tables[i];
        uint32_t base = i * 4 * MB;
        for (uint32_t j = 0; j < 1024; j++)
            pt[j] = (base + j * PAGE_SIZE) | PTE_P | PTE_W;
    }

    paging_enable();
    pmm_init();
}