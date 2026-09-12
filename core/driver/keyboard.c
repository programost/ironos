#include "inc/keyboard.h"
#include "inc/asmfunc.h"
#include "inc/vga.h"
#include "inc/pic.h"

#define KBD_DATA_PORT    0x60
#define KBD_BUFFER_SIZE  256

/* Скан-код set 1, без Shift */
static const char keymap[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`', 0,
    '\\','z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' ',
};

static const char keymap_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~', 0,
    '|','Z','X','C','V','B','N','M','<','>','?', 0, '*', 0, ' ',
};

static volatile int shift_pressed = 0;
static volatile int ctrl_pressed  = 0;
static volatile int caps_lock     = 0;

static volatile char kbd_buffer[KBD_BUFFER_SIZE];
static volatile int  kbd_head = 0;
static volatile int  kbd_tail = 0;

static void kbd_push(char c) {
        int next = (kbd_head + 1) % KBD_BUFFER_SIZE;
        if (next == kbd_tail) return;  
        kbd_buffer[kbd_head] = c;
        kbd_head = next;
}

int keyboard_has_char(void) { return kbd_head != kbd_tail; }

char keyboard_get_char(void) {
        while (!keyboard_has_char())
                __asm__ volatile ("hlt");   
        char c = kbd_buffer[kbd_tail];
        kbd_tail = (kbd_tail + 1) % KBD_BUFFER_SIZE;
        return c;
}

void keyboard_handler_c(registers_t* regs) {
        (void)regs;
        uint8_t sc = inb(KBD_DATA_PORT);

        switch (sc) {
                case 0x2A: case 0x36: shift_pressed = 1; return;
                case 0xAA: case 0xB6: shift_pressed = 0; return;
                case 0x1D: ctrl_pressed = 1; return;
                case 0x9D: ctrl_pressed = 0; return;
                case 0x3A: caps_lock = !caps_lock; return;
        }

        if (sc & 0x80) return;  

        char c = shift_pressed ? keymap_shift[sc] : keymap[sc];

        if (caps_lock && !shift_pressed && c >= 'a' && c <= 'z')
                c = (char)(c - 32);

        if (c) kbd_push(c);
}

void keyboard_init(void) {
        while (inb(0x64) & 0x02) { }
        pic_set_mask(0);          /* явно заглушаем таймер */
        pic_set_mask(2);          /* и каскад, если не нужен */
        irq_install_handler(1, keyboard_handler_c);
        pic_clear_mask(1);
}