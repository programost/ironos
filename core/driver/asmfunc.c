#include "inc/types.h"
#include "inc/asmfunc.h"

unsigned char port_byte_in(unsigned short port) {
    unsigned char result;
    __asm__("in %%dx, %%al" : "=a" (result) : "d" (port));
    return result;
}

void port_byte_out(unsigned short port, unsigned char data) {
    __asm__("out %%al, %%dx" : : "a" (data), "d" (port));
}

uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ __volatile__ ( "inb %w1, %b0" : "=a"(ret) : "Nd"(port) : "memory" );
    return ret;
}

void outb(uint16_t port, uint8_t val) {
    __asm__ __volatile__ ( "outb %b0, %w1" : : "a"(val), "Nd"(port) : "memory" );
}

// Чтение слова (16 бит) из порта (inw)
uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ __volatile__ ( "inw %w1, %w0" : "=a"(ret) : "Nd"(port) : "memory" );
    return ret;
}

// Запись слова (16 бит) в порт (outw)
void outw(uint16_t port, uint16_t val) {
    __asm__ __volatile__ ( "outw %w0, %w1" : : "a"(val), "Nd"(port) : "memory" );
}

// Чтение двойного слова (32 бита) из порта (inl)
uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ __volatile__ ( "inl %w1, %0" : "=a"(ret) : "Nd"(port) : "memory" );
    return ret;
}

// Запись двойного слова (32 бита) в порт (outl)
void outl(uint16_t port, uint32_t val) {
    __asm__ __volatile__ ( "outl %0, %w1" : : "a"(val), "Nd"(port) : "memory" );
}

void insw(uint16_t port, void* buf, uint32_t count) {
    __asm__ __volatile__ ( "cld; rep insw" : : "d"(port), "D"(buf), "c"(count) : "memory" );
}

void outsw(uint16_t port, const void* buf, uint32_t count) {
    __asm__ __volatile__ ( "cld; rep outsw" : : "d"(port), "S"(buf), "c"(count) : "memory" );
}

// Небольшая задержка (полезно при работе со старыми контроллерами вроде PIC)
void io_wait(void) {
    outb(0x80, 0); // Порт 0x80 свободен для записи после POST
}