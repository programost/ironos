#include "inc/tss.h"
#include "inc/gdt.h"
#include "inc/kstr.h"
#include "inc/vga.h"

tss_t g_tss;

void tss_init(uint32_t esp0) {
    k_memset(&g_tss, 0, sizeof(g_tss));
    g_tss.ss0       = GDT_KERNEL_DATA;
    g_tss.esp0      = esp0;
    g_tss.iomap_base = sizeof(g_tss);

    gdt_set_tss((uint32_t)&g_tss, sizeof(g_tss) - 1);
    __asm__ volatile ("ltr %%ax" :: "a"((uint16_t)GDT_TSS));

    kprintf("  TSS loaded (esp0=%x ss0=%x)\n", esp0, GDT_KERNEL_DATA);
}