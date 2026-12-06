/**
 *    rtc_init.c
 *    On-chip Real-Time Clock (RTC) initialization for LPC2148 / LPC2129.
 *
 * On LPC2148, configures CCR = 0x11 (CLKSRC=1, CLKEN=1) so the RTC runs
 * directly from the dedicated external 32.768 kHz crystal oscillator.
 */

#include "smart_gate.h"

/**
 *  Initializes and enables the internal RTC according to target CPU.
 */
void init_rtc(void) {
#if (CPU == LPC2129)
  /* Reset RTC Clock Tick Counter via CCR bit 1 (CTCRST) */
  CCR = (1 << CLK_RES);
  /* Load integer and fractional prescalers to derive 32.768 kHz from PCLK */
  PREINT = PRE_INT;
  PREFRAC = PRE_FRACK;
  /* Enable RTC time counters via CCR bit 0 (CLKEN) */
  CCR = (1 << CLK_EN);
#elif (CPU == LPC2148)
  /* CCR bit 4 (CLKSRC=1): external 32.768 kHz crystal; bit 0 (CLKEN=1): enable
   */
  CCR = (1 << 4) | (1 << 0);
#endif
}
