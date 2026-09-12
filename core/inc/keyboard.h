#pragma once
#include "types.h"
#include "idt.h"

void keyboard_init(void);            /* регистрирует IRQ1 */
int  keyboard_has_char(void);        /* есть ли символ в буфере */
char keyboard_get_char(void);        /* блокирующее чтение */
void keyboard_handler_c(registers_t* regs);  /* вызывается из IRQ */