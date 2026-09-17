#include "inc/gdt.h"

typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed)) gdt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdt_ptr_t;

static gdt_entry_t gdt[6];
static gdt_ptr_t   gp;

static void set_gate(int i, uint32_t base, uint32_t limit,
                     uint8_t access, uint8_t gran) {
    gdt[i].base_low    = base & 0xFFFF;
    gdt[i].base_mid    = (base >> 16) & 0xFF;
    gdt[i].base_high   = (base >> 24) & 0xFF;
    gdt[i].limit_low   = limit & 0xFFFF;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[i].access      = access;
}

void gdt_init(void) {
    set_gate(0, 0, 0,          0,    0);       /* null */
    set_gate(1, 0, 0xFFFFF,    0x9A, 0xCF);    /* kcode: 0x08 */
    set_gate(2, 0, 0xFFFFF,    0x92, 0xCF);    /* kdata: 0x10 */
    set_gate(3, 0, 0xFFFFF,    0xFA, 0xCF);    /* ucode: 0x18 */
    set_gate(4, 0, 0xFFFFF,    0xF2, 0xCF);    /* udata: 0x20 */

    gp.limit = sizeof(gdt) - 1;
    gp.base  = (uint32_t)&gdt;

    __asm__ volatile (
        "lgdt %0\n"
        "ljmp $0x08, $1f\n"
        "1:\n"
        "mov $0x10, %%ax\n"
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        "mov %%ax, %%ss\n"
        :
        : "m"(gp)
        : "eax", "memory"
    );
}

void gdt_set_tss(uint32_t base, uint32_t limit) {
    set_gate(5, base, limit, 0x89, 0x00);      /* avail 32-bit TSS: 0x28 */
}