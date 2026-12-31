/*
 * dalearch.h -- machine architecture profile for the Dale interpreter.
 *
 * (C) 1984 Jack S. Kelliher.  Machine-width profile added November 2026.
 *
 * Defines the fixed-width type family the interpreter is written
 * against, so ONE source tree compiles across the machine families:
 *
 *      8/16-bit hosted targets   pre-ANSI K&R C
 *      32-bit targets            K&R C, C89, C99 and later
 *      64-bit targets            LP64 Unix, LLP64 Windows, C and C++
 *
 * Family members (the machine's natural widths -- a Dale program
 * reads them at runtime through the sys width primitives, manual
 * 2.A.15):
 *
 *      DALE_CHAR     the machine byte
 *      DALE_SHORT    halfword integer
 *      DALE_INT      the compiler's int
 *      DALE_LONG     the compiler's long
 *      DALE_LONGEST  the widest integer that fits in a machine
 *                    ADDRESS: the width of a Dale integer.  Dale
 *                    stores integer values in object slots the size
 *                    of a pointer, so the language integer is the
 *                    machine's address-word integer -- 16 bits on
 *                    the 16-bit machines, 32 on ILP32, 64 on
 *                    LP64/LLP64, exactly as C's int and long tracked
 *                    the word on the older 8/16/32-bit families.
 *      DALE_ULONGEST same width, unsigned (bitmask operations)
 *      DALE_INTPTR   integer that holds a machine address
 *      DALE_FLOAT    single real
 *      DALE_DOUBLE   double real
 *      DALE_REAL     the interpreter's preferred real (double today)
 *
 * DALE_LONGEST_FMT is the printf format that prints a DALE_LONGEST.
 * DALE_BITS(t) is the width of family member t in bits, as a C
 * constant expression (usable in code, NOT in #if).
 *
 * Portability contract: this file uses ONLY #ifdef, #ifndef,
 * #else, #endif, #define and typedef -- no #if, no #elif, no
 * string-literal concatenation, no function prototypes, no C99
 * keywords -- so it preprocesses and compiles under pre-ANSI K&R C
 * as well as C89/C99/C11 and C++.  Machine classes are recognized
 * by the macros their compilers define; an unrecognized target
 * falls back to the classic model where long == the address word
 * (PDP-11, VAX, every flat 32-bit model).
 *
 * Overrides: every family member can be pinned from the compiler
 * command line before this file is included, e.g.
 *
 *      -DDALE_LONGEST_TYPEDEF=int      16-bit museum target whose
 *                                      pointers are 16-bit (the
 *                                      fallback long is 32-bit there)
 *      -DDALE_INTPTR_TYPEDEF=long      far/segmented 16-bit target
 *
 * Do NOT raise DALE_LONGEST above the pointer width (e.g. long long
 * on ILP32): Dale can only store pointer-sized integer values, so
 * wider values would truncate.  When DALE_LONGEST_TYPEDEF is
 * overridden, override DALE_LONGEST_FMT to match ("%ld" for long,
 * "%lld" for long long, "%d" for int).
 */

#ifndef DALEARCH_H
#define DALEARCH_H

/* ---- DALE_LONGEST / DALE_ULONGEST / DALE_LONGEST_FMT -------------- */
/* The widest integer that fits in a machine address (see the file
   header): the width of a Dale integer.  First matching branch wins. */

#ifndef DALE_LONGEST_TYPEDEF
#  ifdef _WIN64                     /* LLP64: long stays 32 bits here */
#    ifdef __GNUC__
#      define DALE_LONGEST_TYPEDEF long long
#      define DALE_LONGEST_FMT "%lld"
#    else
#      define DALE_LONGEST_TYPEDEF __int64
#      define DALE_LONGEST_FMT "%lld"   /* MSVC 2015+/UCRT; older: override to "%I64d" */
#    endif
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef __LP64__                   /* 64-bit Unix: long IS the word */
#    define DALE_LONGEST_TYPEDEF long
#    define DALE_LONGEST_FMT "%ld"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef _LP64                      /* the Solaris-era spelling */
#    define DALE_LONGEST_TYPEDEF long
#    define DALE_LONGEST_FMT "%ld"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef __64BIT__                  /* the AIX spelling */
#    define DALE_LONGEST_TYPEDEF long
#    define DALE_LONGEST_FMT "%ld"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef __AVR__                    /* 8-bit AVR: 16-bit int, 16-bit */
#    define DALE_LONGEST_TYPEDEF int    /* near pointers (far: override) */
#    define DALE_LONGEST_FMT "%d"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef __MSP430__                 /* 16-bit MSP430 (20-bit ptrs: override) */
#    define DALE_LONGEST_TYPEDEF int
#    define DALE_LONGEST_FMT "%d"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  ifdef __SDCC__                   /* Small Device C Compiler: 8080/z80/8051 */
#    define DALE_LONGEST_TYPEDEF int
#    define DALE_LONGEST_FMT "%d"
#  endif
#endif
#ifndef DALE_LONGEST_TYPEDEF
#  define DALE_LONGEST_TYPEDEF long /* K&R / C89 default: PDP-11, VAX and */
#  define DALE_LONGEST_FMT "%ld"    /* flat 32-bit models, where long == */
#endif                              /* the address word                  */
#ifndef DALE_LONGEST_FMT            /* TYPEDEF overridden without FMT */
#  define DALE_LONGEST_FMT "%ld"
#endif

typedef DALE_LONGEST_TYPEDEF DALE_LONGEST;
typedef unsigned DALE_LONGEST_TYPEDEF DALE_ULONGEST;

/* ---- DALE_INTPTR: the integer that holds a machine address -------- */
/* Same selection as DALE_LONGEST (they coincide on every modern
   family); kept a separate name because they answer different
   questions, and because segmented (far pointer) targets override
   this one alone. */

#ifndef DALE_INTPTR_TYPEDEF
#  ifdef _WIN64
#    ifdef __GNUC__
#      define DALE_INTPTR_TYPEDEF long long
#    else
#      define DALE_INTPTR_TYPEDEF __int64
#    endif
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __LP64__
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef _LP64
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __64BIT__
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef _ILP32__                   /* 32-bit flat models: int == long == ptr */
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef _ILP32
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __i386__
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __i386
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __arm__                    /* 32-bit ARM (not defined on aarch64) */
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __m68k__
#    define DALE_INTPTR_TYPEDEF long
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __AVR__
#    define DALE_INTPTR_TYPEDEF int
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __MSP430__
#    define DALE_INTPTR_TYPEDEF int
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  ifdef __SDCC__
#    define DALE_INTPTR_TYPEDEF int
#  endif
#endif
#ifndef DALE_INTPTR_TYPEDEF
#  define DALE_INTPTR_TYPEDEF long  /* default; segmented targets override */
#endif

typedef DALE_INTPTR_TYPEDEF DALE_INTPTR;

/* ---- the natural-width family -------------------------------------- */

#ifndef DALE_CHAR_TYPEDEF
#  define DALE_CHAR_TYPEDEF char
#endif
typedef DALE_CHAR_TYPEDEF DALE_CHAR;

#ifndef DALE_SHORT_TYPEDEF
#  define DALE_SHORT_TYPEDEF short
#endif
typedef DALE_SHORT_TYPEDEF DALE_SHORT;

#ifndef DALE_INT_TYPEDEF
#  define DALE_INT_TYPEDEF int
#endif
typedef DALE_INT_TYPEDEF DALE_INT;

#ifndef DALE_LONG_TYPEDEF
#  define DALE_LONG_TYPEDEF long
#endif
typedef DALE_LONG_TYPEDEF DALE_LONG;

#ifndef DALE_FLOAT_TYPEDEF
#  define DALE_FLOAT_TYPEDEF float
#endif
typedef DALE_FLOAT_TYPEDEF DALE_FLOAT;

#ifndef DALE_DOUBLE_TYPEDEF
#  define DALE_DOUBLE_TYPEDEF double
#endif
typedef DALE_DOUBLE_TYPEDEF DALE_DOUBLE;

/* the interpreter's preferred real: double everywhere today; a
   float-only target overrides it to float */
#ifndef DALE_REAL_TYPEDEF
#  define DALE_REAL_TYPEDEF double
#endif
typedef DALE_REAL_TYPEDEF DALE_REAL;

/* DALE_REAL_FMT - the printf format that prints a DALE_REAL (manual
   2.A.20).  %g shows up to six significant digits and trims trailing
   zeros - the 1984-flavored choice; it serves float and double
   alike, so only a target with no %g-style format needs to override
   it.  Whole-number reals still show a point: realprint() (daleprm.c)
   appends ".0" when %g produced neither a point nor an exponent. */
#ifndef DALE_REAL_FMT
#  define DALE_REAL_FMT "%g"
#endif

/* ---- width of a family member, in bits ----------------------------- */
/* A C constant expression: usable in code (the sys width primitives
   report these to Dale programs), NOT usable in #if -- which is why
   this header contains no preprocessor arithmetic anywhere. */
#define DALE_BITS(t) ((DALE_LONGEST)(sizeof(t)*8))

#endif /* DALEARCH_H */
