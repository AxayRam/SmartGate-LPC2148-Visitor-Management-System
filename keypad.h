/**
 *    keypad.h
 *    Declarations for 4x4 matrix keypad initialization and key scanning.
 */

#ifndef KEYPAD_H
#define KEYPAD_H

/*----------------------------------------------------------------------------
 * 4x4 Matrix Keypad Function Prototypes
 *----------------------------------------------------------------------------*/
void keypad_int(
    void); /* Configure P1.16-P1.19 (rows out) & P1.20-P1.23 (cols in) */
char find_key(void); /* Blocking scan; returns pressed ASCII key on release */
int check_col(void); /* Reads active-low columns (20-23) with 20 ms debounce */

#endif /* KEYPAD_H */
