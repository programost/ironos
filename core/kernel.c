#include "inc/vga.h"
#include "inc/types.h"
#include "inc/klog.h"
#include "inc/asmfunc.h"
#include "inc/idt.h"
#include "inc/pic.h"
#include "inc/keyboard.h"
#include "inc/gdt.h"
#include "inc/serial.h"
#include "inc/dbus.h"
#include "inc/part.h"
#include "inc/mem.h"
#include "inc/tss.h"
#include "inc/errors.h"

#define MULTIBOOT_MAGIC   0x1BADB002
#define MULTIBOOT_FLAGS   0x1   /* meminfo */

typedef unsigned int u32;

typedef struct {
    u32 magic, flags, checksum;
} __attribute__((packed)) multiboot_header_t;

typedef struct {
    u32 flags;
    u32 mem_lower;
    u32 mem_upper;
} __attribute__((packed)) multiboot_info_t;

static u32 mb_info;

__attribute__((section(".multiboot")))
multiboot_header_t multiboot_header = {
    MULTIBOOT_MAGIC,
    MULTIBOOT_FLAGS,
    -(MULTIBOOT_MAGIC + MULTIBOOT_FLAGS)
};

unsigned char stack[16384] __attribute__((aligned(16)));
unsigned char* stack_top = stack + sizeof(stack);

void kmain(void);

__attribute__((naked)) void _start(void) {
    __asm__ __volatile__ (
        "movl %1, %%esp\n"
        "movl %%ebx, %0\n"
        "call kmain\n"
        "1: hlt\n"
        "jmp 1b\n"
        : "=m"(mb_info)
        : "m"(stack_top)
        : "memory"
    );
}

void kmain(void) {
    serial_init();
    kclean();
    klog(0, " Iron os has inited.\n");

    gdt_init();
    klog(0, " GDT inited.\n");

    pic_remap(0x20, 0x28);
    klog(0, " PIC inited.\n");

    idt_init();
    klog(0, " IDT inited.\n");

    {
        u32 total_kb = 32 * 1024;
        multiboot_info_t* mi = (multiboot_info_t*)mb_info;
        if (mi && (mi->flags & 1))
            total_kb = mi->mem_upper + 1024;
        mem_init(total_kb);
    }
    tss_init((u32)stack_top);

    {
        u32 t_vaddr = 0x30000000;
        u32 phys = paging_alloc_page(t_vaddr, PTE_U | PTE_W);
        if (phys) {
            volatile u32 *p = (volatile u32*)t_vaddr;
            *p = 0xDEADBEEF;
            kprintf("  Paging test: map %x -> %x, rw=%x -> OK\n",
                    t_vaddr, phys, *p);
            paging_unmap(t_vaddr);
            pmm_free_page(phys);
        } else {
            klog(3, " Paging test: no free page!\n");
        }
    }

    keyboard_init();
    klog(0, " Keyboard ready. Type something.\n");

    dbus_init();
    dbus_probe();
    klog(0, " Block devices scanned.\n");
    part_probe();
    klog(0, " Partitions scanned.\n");

    kprintf(" [SYS] %d block devices registered\n", (int)dbus_count());

    for (size_t i = 0; i < dbus_count(); i++) {
        block_device_t* dev = dbus_get(i);
        if (!dev) continue;
        kprintf("  %s type=%d sectors=%d\n",
                dev->name, dev->type,
                (int)(dev->total_sectors >> 11));
    }

    block_device_t* part0 = NULL;
    for (size_t i = 0; i < dbus_count(); i++) {
        block_device_t* dev = dbus_get(i);
        if (dev && dev->type == DEV_TYPE_PART) { part0 = dev; break; }
    }
    if (part0) {
        uint8_t bs[512];
        int rc = dbus_read(part0, 0, 1, bs);
        kprintf("  %s read sector0: rc=%d", part0->name, rc);
        if (rc == ERR_OK)
            kprintf(" jump=%x%x%x", bs[0], bs[1], bs[2]);
        kprintf("\n");
    }

    __asm__ __volatile__ ("sti");

    for (;;) {
        char c = keyboard_get_char();
        putChar(c);
    }
}