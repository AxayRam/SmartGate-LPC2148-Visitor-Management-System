/**
 * @file    keypad.h
 * @brief   Declarations for 4x4 matrix keypad initialization and key scanning.
 */

#ifndef KEYPAD_H /* Include guard: prevent multiple inclusion    */
#define KEYPAD_H /* Define KEYPAD_H guard macro                  */

/*----------------------------------------------------------------------------
 * 4x4 Matrix Keypad Function Prototypes
 *----------------------------------------------------------------------------*/
void keypad_int(void); /* Prototype: init P1.16-P1.19 out & P1.20-23 in*/
char find_key(void);   /* Prototype: blocking key scan with release    */
int check_col(void);   /* Prototype: read active column with 20ms deb. */

#endif /* KEYPAD_H */ /* End of KEYPAD_H include guard                */
