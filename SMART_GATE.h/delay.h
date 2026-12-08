/**
 * @file    delay.h
 * @brief   Declarations for software blocking delay routines.
 */

#ifndef DELAY_H /* Include guard: prevent multiple inclusion    */
#define DELAY_H /* Define DELAY_H guard macro                   */

/*----------------------------------------------------------------------------
 * Software Delay Function Prototypes
 *----------------------------------------------------------------------------*/
void delay_us(unsigned long int t); /* Prototype: microsecond blocking delay */
void delay_ms(unsigned long int t); /* Prototype: millisecond blocking delay */
void delay_s(unsigned long int t);  /* Prototype: second blocking delay  */

#endif /* DELAY_H */ /* End of DELAY_H include guard                 */
