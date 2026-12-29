/* Arrays and tables in a 16K bank. */
#ifndef BANK_H
#define BANK_H

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is  static type name[size];
 * An array in a 16K bank makes z80asm warn "integer range" where the code takes
 * the high byte of its address. Through a pointer it does not. */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *const name = name##_room

#endif
