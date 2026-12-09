#ifndef STUB_STANDARD_TYPES_H
#define STUB_STANDARD_TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef int8_t   sint8;
typedef int16_t  sint16;
typedef int32_t  sint32;
typedef bool     boolean;

#ifndef TRUE
    #define TRUE  ( ( boolean ) true )
#endif
#ifndef FALSE
    #define FALSE ( ( boolean ) false )
#endif

#endif
