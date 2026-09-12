#include "inc/pic.h"
#include "inc/asmfunc.h"

#define ICW1_ICW4       0x01
#define ICW1_SINGLE     0x02
#define ICW1_INTERVAL4  0x04
#define ICW1_LEVEL      0x08
#define ICW1_INIT       0x10
#define ICW4_8086       0x01

void pic_remap(int offset1, int offset2) {
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);

    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    io_wait();

    outb(PIC1_DATA, (uint8_t)offset1);
    io_wait();
    outb(PIC2_DATA, (uint8_t)offset2);
    io_wait();

    outb(PIC1_DATA, 0x04);   /* slave на IRQ2 */
    io_wait();
    outb(PIC2_DATA, 0x02);   /* cascade identity */
    io_wait();

    outb(PIC1_DATA, ICW4_8086);
    io_wait();
    outb(PIC2_DATA, ICW4_8086);
    io_wait();

    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);
}

void pic_set_mask(uint8_t irq) {
    uint16_t port;
    uint8_t value;
    if (irq < 8) port = PIC1_DATA;
    else { port = PIC2_DATA; irq -= 8; }
    value = inb(port) | (1 << irq);
    outb(port, value);
}

void pic_clear_mask(uint8_t irq) {
    uint16_t port;
    uint8_t value;
    if (irq < 8) port = PIC1_DATA;
    else { port = PIC2_DATA; irq -= 8; }
    value = inb(port) & ~(1 << irq);
    outb(port, value);
}