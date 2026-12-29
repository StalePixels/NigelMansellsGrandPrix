#ifndef BANK_H
#define BANK_H

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is
 *     static type name[size];
 * z80asm warns "integer range" where code takes the high byte of the address of
 * an array in a 16K bank. Through a pointer it does not. */
#ifdef HOST
#define BANK_ARRAY(type, name, size) static type name[size]
#define BANK_TABLE(type, name) static const type *name = name##_room
#else
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room
#define BANK_TABLE(type, name) static const type *name = name##_room
#endif

#endif
