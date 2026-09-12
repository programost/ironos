#pragma once
#include "types.h"

typedef struct {
    uint16_t base_low;
    uint16_t sel;
    uint8_t  always0;
    uint8_t  flags;
    uint16_t base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idt_ptr_t;

/* Структура, которую мы передаём в C-обработчик из ассемблерного стаба.
   Порядок полей ОБЯЗАТЕЛЬНО совпадает с порядком push в interrupts.asm. */
typedef struct {
    uint32_t ds;                                     /* push ds (после pusha) */
    uint32_t edi, esi, ebp, esp_dummy, ebx, edx, ecx, eax;  /* pusha */
    uint32_t int_no, err_code;                       /* стаб */
    uint32_t eip, cs, eflags, useresp, ss;           /* CPU */
} __attribute__((packed)) registers_t;

typedef void (*isr_t)(registers_t*);

void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);

/* Регистрация обработчиков исключений и IRQ */
void isr_install_handler(uint8_t num, isr_t handler);
void irq_install_handler(uint8_t irq, isr_t handler);