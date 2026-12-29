/* Arrays in a 16K bank. */
#ifndef BANK_H
#define BANK_H

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is  static type name[size];
 * An array in a 16K bank makes z80asm warn "integer range" where the code takes
 * the high byte of its address. Through a pointer it does not. */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room

/* After  static const type name_room[] = { ... };
 * WORKAROUND(z88dk bank-static-local-init): the plain place of a table for one
 * function is inside it. There the pointer does not get its value in a bank, so
 * the table and this line are at file level. */
#define BANK_TABLE(type, name) static const type *name = name##_room

#endif
