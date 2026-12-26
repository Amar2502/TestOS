#ifndef COMMON_STRING_H         // Prevent multiple inclusion of string.h
#define COMMON_STRING_H         // Mark COMMON_STRING_H as defined

#include "common/types.h"       // Include size_t type definition

size_t strlen(const char* str);                                 // Count characters in a string until '\0'
int    strcmp(const char* s1, const char* s2);                  // Compare two full strings (0 means equal)
int    strncmp(const char* s1, const char* s2, size_t n);       // Compare at most n characters of two strings
char*  strcpy(char* dest, const char* src);                     // Copy string src into dest (including '\0')
void*  memset(void* dest, int val, size_t len);                 // Fill len bytes of memory at dest with val
void*  memcpy(void* dest, const void* src, size_t len);         // Copy len bytes from src to dest

#endif                          // End of COMMON_STRING_H header guard
