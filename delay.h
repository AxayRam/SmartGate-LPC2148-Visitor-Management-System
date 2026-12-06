/**
 *    delay.h
 *    Declarations for software blocking delay routines.
 */

#ifndef DELAY_H
#define DELAY_H

/*----------------------------------------------------------------------------
 * Software Delay Function Prototypes
 *----------------------------------------------------------------------------*/
void delay_us(unsigned long int t); /* Approximate microsecond blocking delay */
void delay_ms(unsigned long int t); /* Approximate millisecond blocking delay */
void delay_s(unsigned long int t);  /* Approximate second blocking delay  */

#endif /* DELAY_H */
