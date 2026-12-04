#include "smart_gate.h"

/* Initialize on-chip RTC according to selected CPU */
void init_rtc(void) {
#if (CPU == LPC2129)
  /* Reset RTC clock via CCR bit 1 */
  CCR = (1 << CLK_RES);
  /* Configure integer and fractional prescalers for 32.768 kHz tick */
  PREINT = PRE_INT;
  PREFRAC = PRE_FRACK;
  /* Enable RTC clock */
  CCR = (1 << CLK_EN);
#elif (CPU == LPC2148)
  /* Enable RTC using external 32.768 kHz oscillator (CLKSRC=1, CLKEN=1) */
  CCR = (1 << 4) | (1 << 0);
#endif
}
