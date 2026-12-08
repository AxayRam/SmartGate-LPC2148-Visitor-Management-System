/**
 * @file    delay.c
 * @brief   Software busy-wait delay routines calibrated for LPC2148 (~60 MHz).
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Approximate microsecond blocking delay.
 * @param t Duration in microseconds.
 */
void delay_us(unsigned long int t) { /* Begin microsecond software delay */
  t *= 12;    /* Scale microseconds to CPU loop count         */
  while (t--) /* Decrement counter until it reaches zero      */
    ;         /* Empty busy-wait loop body                    */
} /* End of delay_us()                            */

/**
 * @brief Approximate second blocking delay.
 * @param t Duration in seconds.
 */
void delay_s(unsigned long int t) { /* Begin second software delay */
  t *= 12000000; /* Scale seconds to CPU loop count (~1 s/unit)  */
  while (t--)    /* Decrement counter until it reaches zero      */
    ;            /* Empty busy-wait loop body                    */
} /* End of delay_s()                             */

/**
 * @brief Approximate millisecond blocking delay.
 * @param t Duration in milliseconds.
 */
void delay_ms(unsigned long int t) { /* Begin millisecond software delay */
  t *= 12000; /* Scale milliseconds to CPU loop count         */
  while (t--) /* Decrement counter until it reaches zero      */
    ;         /* Empty busy-wait loop body                    */
} /* End of delay_ms()                            */
