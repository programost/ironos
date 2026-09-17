#include "inc/vga.h"
#include "inc/asmfunc.h"
#include "inc/serial.h"

static unsigned char currentColor = BASE_COLOR;
static int cursorOffset = 0;

static const unsigned char ansiToVga[8] = {
    COLOR_BLACK, COLOR_RED, COLOR_GREEN, COLOR_BROWN,
    COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN, COLOR_LIGHT_GREY
};

static const unsigned char ansiToVgaBright[8] = {
    COLOR_DARK_GREY, COLOR_LIGHT_RED, COLOR_LIGHT_GREEN, COLOR_YELLOW,
    COLOR_LIGHT_BLUE, COLOR_LIGHT_MAGENTA, COLOR_LIGHT_CYAN, COLOR_WHITE
};

void memoryCopy(char *source, char *dest, int nbytes) {
    for (int i = 0; i < nbytes; i++) dest[i] = source[i];
}

int scroll(int offset) {
    memoryCopy(
        (char *)(VIDEO_ADDRESS + getOffset(0, 1)),
        (char *)(VIDEO_ADDRESS + getOffset(0, 0)),
        MAX_COLS * (MAX_ROWS - 1) * 2
    );
    for (int col = 0; col < MAX_COLS; col++)
        setCharAtVideoMemory(' ', getOffset(col, MAX_ROWS - 1));
    return offset - 2 * MAX_COLS;
}

int nline(int offset) {
    return getOffset(0, getRowFromOffset(offset) + 1);
}

void setCharAtVideoMemoryColor(char character, int offset, unsigned char color) {
    unsigned char *vidmem = (unsigned char *)VIDEO_ADDRESS;
    vidmem[offset]     = character;
    vidmem[offset + 1] = color;
}

void setCharAtVideoMemory(char character, int offset) {
    setCharAtVideoMemoryColor(character, offset, BASE_COLOR);
}

void setCursor(int offset) {
    offset /= 2;
    port_byte_out(VGA_CTRL_REGISTER, VGA_OFFSET_HIGH);
    port_byte_out(VGA_DATA_REGISTER, (unsigned char)(offset >> 8));
    port_byte_out(VGA_CTRL_REGISTER, VGA_OFFSET_LOW);
    port_byte_out(VGA_DATA_REGISTER, (unsigned char)(offset & 0xff));
}

int getCursor(void) {
    port_byte_out(VGA_CTRL_REGISTER, VGA_OFFSET_HIGH);
    int offset = port_byte_in(VGA_DATA_REGISTER) << 8;
    port_byte_out(VGA_CTRL_REGISTER, VGA_OFFSET_LOW);
    offset += port_byte_in(VGA_DATA_REGISTER);
    return offset * 2;
}

int getRowFromOffset(int offset) {
    return offset / (2 * MAX_COLS);
}

int getOffset(int col, int row) {
    return 2 * (row * MAX_COLS + col);
}

void putChar(char c) {
    if (cursorOffset >= MAX_ROWS * MAX_COLS * 2)
        cursorOffset = scroll(cursorOffset);

    serial_putc(c);

    switch (c) {
        case '\n':
            cursorOffset = nline(cursorOffset);
            break;
        case '\r':
            cursorOffset = getOffset(0, getRowFromOffset(cursorOffset));
            break;
        case '\t': {
            int col = (cursorOffset / 2) % MAX_COLS;
            do {
                setCharAtVideoMemoryColor(' ', cursorOffset, currentColor);
                cursorOffset += 2;
                col++;
            } while ((col & 7) != 0 && col < MAX_COLS);
            break;
        }
        case '\b':
            if (cursorOffset >= 2) {
                cursorOffset -= 2;
                setCharAtVideoMemoryColor(' ', cursorOffset, currentColor);
            }
            break;
        default:
            setCharAtVideoMemoryColor(c, cursorOffset, currentColor);
            cursorOffset += 2;
            break;
    }
    setCursor(cursorOffset);
}

static void printStr(const char *s) {
    while (*s) putChar(*s++);
}

static void printDec(int n) {
    char buf[12];
    int i = 0;
    unsigned int u;
    if (n < 0) { putChar('-'); u = (unsigned int)(-(long)n); }
    else u = (unsigned int)n;
    if (u == 0) { putChar('0'); return; }
    while (u) { buf[i++] = (char)('0' + (u % 10)); u /= 10; }
    while (i--) putChar(buf[i]);
}

static void printUnsigned(unsigned int u) {
    char buf[12];
    int i = 0;
    if (u == 0) { putChar('0'); return; }
    while (u) { buf[i++] = (char)('0' + (u % 10)); u /= 10; }
    while (i--) putChar(buf[i]);
}

static void printHex(unsigned int v) {
    char buf[12];
    int i = 0;
    if (v == 0) { putChar('0'); return; }
    while (v) {
        unsigned int d = v & 0xF;
        buf[i++] = (char)(d < 10 ? '0' + d : 'a' + (d - 10));
        v >>= 4;
    }
    while (i--) putChar(buf[i]);
}

static int handleAnsi(const char *seq) {
    if (seq[0] != '\033' || seq[1] != '[') return 0;

    int i = 2;
    int params[8];
    int np = 0;
    int cur = 0, hasCur = 0;

    for (;;) {
        char c = seq[i];
        if (c >= '0' && c <= '9') {
            cur = cur * 10 + (c - '0');
            hasCur = 1;
            i++;
        } else if (c == ';') {
            if (hasCur && np < 8) params[np++] = cur;
            cur = 0;
            hasCur = 0;
            i++;
        } else {
            break;
        }
    }
    if (hasCur && np < 8) params[np++] = cur;
    if (seq[i] != 'm') return 0;

    if (np == 0) {
        currentColor = BASE_COLOR;
    } else {
        for (int k = 0; k < np; k++) {
            int p = params[k];
            unsigned char fg = currentColor & 0x0F;
            unsigned char bg = (currentColor >> 4) & 0x0F;

            if (p == 0) {
                currentColor = BASE_COLOR;
            } else if (p == 1) {
                if (fg < 8) fg |= 0x08;
                currentColor = VGA_COLOR(fg, bg);
            } else if (p == 22) {
                if (fg >= 8) fg &= 0x07;
                currentColor = VGA_COLOR(fg, bg);
            } else if (p >= 30 && p <= 37) {
                currentColor = VGA_COLOR(ansiToVga[p - 30], bg);
            } else if (p >= 40 && p <= 47) {
                currentColor = VGA_COLOR(fg, ansiToVga[p - 40]);
            } else if (p >= 90 && p <= 97) {
                currentColor = VGA_COLOR(ansiToVgaBright[p - 90], bg);
            } else if (p >= 100 && p <= 107) {
                currentColor = VGA_COLOR(fg, ansiToVgaBright[p - 100]);
            }
        }
    }
    return i + 1;
}

void kprintf(const char *fmt, ...) {
    cursorOffset = getCursor();

    va_list ap;
    va_start(ap, fmt);

    const char *p = fmt;
    while (*p) {
        if (*p == '\033') {
            int consumed = handleAnsi(p);
            if (consumed > 0) { p += consumed; continue; }
        }
        if (*p == '%') {
            p++;
            switch (*p) {
                case 's': printWithAnsi(va_arg(ap, const char *)); break;
                case 'd':
                case 'i': printDec(va_arg(ap, int)); break;
                case 'u': printUnsigned(va_arg(ap, unsigned int)); break;
                case 'x':
                case 'p': printHex(va_arg(ap, unsigned int)); break;
                case 'c': putChar((char)va_arg(ap, int)); break;
                case '%': putChar('%'); break;
                default:
                    putChar('%');
                    putChar(*p);
                    break;
            }
            p++;
            continue;
        }
        putChar(*p++);
    }

    va_end(ap);
    setCursor(cursorOffset);
}

void kclean(void) {
    for (int i = 0; i < MAX_COLS * MAX_ROWS; ++i)
        setCharAtVideoMemory(' ', i * 2);
    setCursor(getOffset(0, 0));
    cursorOffset = 0;
    currentColor = BASE_COLOR;
}

static void printWithAnsi(const char *s) {
    while (*s) {
        if (*s == '\033') {
            int consumed = handleAnsi(s);
            if (consumed > 0) {
                s += consumed;
                continue;
            }
        }
        putChar(*s++);
    }
}