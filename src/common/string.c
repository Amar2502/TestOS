#include "common/string.h"

size_t strlen(const char* str) {
	size_t len = 0;
	while (str[len] != '\0') {
		len++;
	}
	return len;
}

int strcmp(const char* s1, const char* s2) {
	while (*s1 != '\0' && (*s1 == *s2)) {
		s1++;
		s2++;
	}
	return (int)((unsigned char)*s1 - (unsigned char)*s2);
}

int strncmp(const char* s1, const char* s2, size_t n) {
	for (size_t i = 0; i < n; i++) {
		if (s1[i] != s2[i] || s1[i] == '\0') {
			return (int)((unsigned char)s1[i] - (unsigned char)s2[i]);
		}
	}
	return 0;
}

char* strcpy(char* dest, const char* src) {
	char* original = dest;
	while (*src != '\0') {
		*dest++ = *src++;
	}
	*dest = '\0';
	return original;
}

void* memset(void* dest, int val, size_t len) {
	uint8_t* ptr = (uint8_t*)dest;
	for (size_t i = 0; i < len; i++) {
		ptr[i] = (uint8_t)val;
	}
	return dest;
}

void* memcpy(void* dest, const void* src, size_t len) {
	uint8_t* d = (uint8_t*)dest;
	const uint8_t* s = (const uint8_t*)src;
	for (size_t i = 0; i < len; i++) {
		d[i] = s[i];
	}
	return dest;
}
