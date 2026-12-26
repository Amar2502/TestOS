#ifndef COMMON_TYPES_H          // Prevent this header from being included twice
#define COMMON_TYPES_H          // Mark COMMON_TYPES_H as defined

typedef unsigned char      uint8_t;   // 8-bit unsigned integer (0 to 255)
typedef signed char        int8_t;    // 8-bit signed integer (-128 to 127)
typedef unsigned short     uint16_t;  // 16-bit unsigned integer (0 to 65,535)
typedef signed short       int16_t;   // 16-bit signed integer (-32,768 to 32,767)
typedef unsigned int       uint32_t;  // 32-bit unsigned integer (0 to ~4.29 billion)
typedef signed int         int32_t;   // 32-bit signed integer (~-2.14B to +2.14B)

typedef uint32_t           size_t;    // Type used for memory sizes and counts (32-bit)

#define NULL ((void*)0)               // Standard null pointer representing memory address 0

#endif                                // End of COMMON_TYPES_H header guard
