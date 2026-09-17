#include "inc/serial.h"
#include "inc/asmfunc.h"

#define SERIAL_COM1      0x3F8
#define LSR_THR_EMPTY    0x20

static void serial_wait_tx(void) {
    while (!(inb(SERIAL_COM1 + 5) & LSR_THR_EMPTY));
}

void serial_init(void) {
    outb(SERIAL_COM1 + 1, 0x00);
    outb(SERIAL_COM1 + 3, 0x80);
    outb(SERIAL_COM1 + 0, 0x01);
    outb(SERIAL_COM1 + 1, 0x00);
    outb(SERIAL_COM1 + 3, 0x03);
    outb(SERIAL_COM1 + 2, 0xC7);
    outb(SERIAL_COM1 + 4, 0x0B);
}

void serial_putc(char c) {
    serial_wait_tx();
    outb(SERIAL_COM1, (uint8_t)c);
}

void serial_puts(const char* s) {
    while (*s) serial_putc(*s++);
}