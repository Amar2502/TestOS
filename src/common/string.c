#include "common/string.h"              // Include freestanding string/memory function prototypes

/* Return the number of characters in `str` before the null terminator '\0' */
size_t strlen(const char* str) {
	size_t len = 0;                     // Counter starting at 0 characters
	while (str[len] != '\0') {          // Keep looping until we hit the end-of-string '\0' byte
		len++;                          // Move counter to next character
	}
	return len;                         // Return total character count
}

/* Compare two strings: returns 0 if equal, <0 if s1 < s2, >0 if s1 > s2 */
int strcmp(const char* s1, const char* s2) {
	while (*s1 != '\0' && (*s1 == *s2)) { // Loop while strings haven't ended and characters match
		s1++;                             // Advance pointer in first string
		s2++;                             // Advance pointer in second string
	}
	return (int)((unsigned char)*s1 - (unsigned char)*s2); // Return difference of first mismatch
}

/* Compare at most the first `n` characters of two strings */
int strncmp(const char* s1, const char* s2, size_t n) {
	for (size_t i = 0; i < n; i++) {                 // Check up to `n` character positions
		if (s1[i] != s2[i] || s1[i] == '\0') {       // Stop if mismatch found or string ends
			return (int)((unsigned char)s1[i] - (unsigned char)s2[i]); // Return character difference
		}
	}
	return 0;                                        // First `n` characters all matched
}

/* Copy string `src` into `dest` (including the final '\0') and return `dest` */
char* strcpy(char* dest, const char* src) {
	char* original = dest;              // Save starting pointer of `dest` to return later
	while (*src != '\0') {              // Loop until end of source string
		*dest++ = *src++;               // Copy current character and advance both pointers
	}
	*dest = '\0';                       // Add null terminator at the end of destination string
	return original;                    // Return original destination pointer
}

/* Fill `len` consecutive bytes starting at `dest` with byte value `val` */
void* memset(void* dest, int val, size_t len) {
	uint8_t* ptr = (uint8_t*)dest;      // Treat destination address as an array of 8-bit bytes
	for (size_t i = 0; i < len; i++) {  // Loop `len` times
		ptr[i] = (uint8_t)val;          // Write byte value `val` into position `i`
	}
	return dest;                        // Return destination pointer
}

/* Copy `len` raw bytes from `src` memory address to `dest` memory address */
void* memcpy(void* dest, const void* src, size_t len) {
	uint8_t* d = (uint8_t*)dest;        // Destination byte pointer
	const uint8_t* s = (const uint8_t*)src; // Source byte pointer
	for (size_t i = 0; i < len; i++) {  // Loop through all `len` bytes
		d[i] = s[i];                    // Copy one byte from source to destination
	}
	return dest;                        // Return destination pointer
}
