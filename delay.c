#include "smart_gate.h"

/* Microsecond software delay */
void delay_us(unsigned long int t) {
  t *= 12;
  while (t--)
    ;
}

/* Second software delay */
void delay_s(unsigned long int t) {
  t *= 12000000;
  while (t--)
    ;
}

/* Millisecond software delay */
void delay_ms(unsigned long int t) {
  t *= 12000;
  while (t--)
    ;
}
