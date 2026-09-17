#pragma once
#include "types.h"

size_t k_strlen(const char* s);
int    k_strcmp(const char* a, const char* b);
char*  k_strncpy(char* dst, const char* src, size_t n);
void   k_memcpy(void* dst, const void* src, size_t n);
void   k_memset(void* dst, int c, size_t n);