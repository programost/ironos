#include "inc/vga.h"
#include "inc/types.h"
#include "inc/klog.h"
#include "inc/asmfunc.h"
#include "inc/idt.h"
#include "inc/pic.h"
#include "inc/keyboard.h"
#include "inc/gdt.h"

#define MULTIBOOT_MAGIC 0x1BADB002
#define MULTIBOOT_FLAGS 0

typedef unsigned int u32;

typedef struct {
    u32 magic, flags, checksum;
} __attribute__((packed)) multiboot_header_t;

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
        "movl %0, %%esp\n"
        "call kmain\n"
        "1: hlt\n"
        "jmp 1b\n"
        :
        : "m"(stack_top)
        : "memory"
    );
}

void kmain(void) {
    kclean();
    klog(0, " Iron os has inited.\n");

    gdt_init();
    klog(0, " GDT inited.\n");

    pic_remap(0x20, 0x28);
    klog(0, " PIC inited.\n");

    idt_init();
    klog(0, " IDT inited.\n");

    keyboard_init();
    klog(0, " Keyboard ready. Type something.\n");

    __asm__ __volatile__ ("sti");

    for (;;) {
        char c = keyboard_get_char();
        putChar(c);
    }
}