#pragma once

typedef __builtin_va_list va_list;

#define va_start(v,l)  __builtin_va_start(v,l)
#define va_arg(v,l)    __builtin_va_arg(v,l)
#define va_end(v)      __builtin_va_end(v)

#define VGA_CTRL_REGISTER    0x3d4
#define VGA_DATA_REGISTER    0x3d5
#define VGA_OFFSET_LOW       0x0f
#define VGA_OFFSET_HIGH      0x0e
#define VIDEO_ADDRESS        0xb8000
#define MAX_ROWS             25
#define MAX_COLS             80

#define COLOR_BLACK          0x0
#define COLOR_BLUE           0x1
#define COLOR_GREEN          0x2
#define COLOR_CYAN           0x3
#define COLOR_RED            0x4
#define COLOR_MAGENTA        0x5
#define COLOR_BROWN          0x6
#define COLOR_LIGHT_GREY     0x7
#define COLOR_DARK_GREY      0x8
#define COLOR_LIGHT_BLUE     0x9
#define COLOR_LIGHT_GREEN    0xA
#define COLOR_LIGHT_CYAN     0xB
#define COLOR_LIGHT_RED      0xC
#define COLOR_LIGHT_MAGENTA  0xD
#define COLOR_YELLOW         0xE
#define COLOR_WHITE          0xF

#define VGA_COLOR(fg,bg)     ((unsigned char)((fg) | ((bg) << 4)))
#define BASE_COLOR           VGA_COLOR(COLOR_LIGHT_GREY, COLOR_BLACK)

void memoryCopy(char *source, char *dest, int nbytes);
int  scroll(int offset);
int  nline(int offset);

void kprintf(const char *fmt, ...);
void kclean(void);
void putChar(char c);

void setCursor(int offset);
int  getCursor(void);
void setCharAtVideoMemory(char character, int offset);
void setCharAtVideoMemoryColor(char character, int offset, unsigned char color);

int  getRowFromOffset(int offset);
int  getOffset(int col, int row);

static void printWithAnsi(const char* s);