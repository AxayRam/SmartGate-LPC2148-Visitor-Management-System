/**
 *    delay.c
 *    Software busy-wait delay routines calibrated for LPC2148 (~60 MHz).
 */

#include "smart_gate.h"

/**
 * @brief Approximate microsecond blocking delay.
 * @param t Duration in microseconds.
 */
void delay_us(unsigned long int t) {
  t *= 12; /* Scale microseconds to loop iterations    */
  while (t--)
    ; /* Busy-wait countdown                      */
}

/**
 *  Approximate second blocking delay.
 *  t Duration in seconds.
 */
void delay_s(unsigned long int t) {
  t *= 12000000; /* Scale seconds to loop iterations         */
  while (t--)
    ; /* Busy-wait countdown                      */
}

/**
 *  Approximate millisecond blocking delay.
 *  t Duration in milliseconds.
 */
void delay_ms(unsigned long int t) {
  t *= 12000; /* Scale milliseconds to loop iterations    */
  while (t--)
    ; /* Busy-wait countdown                      */
}
