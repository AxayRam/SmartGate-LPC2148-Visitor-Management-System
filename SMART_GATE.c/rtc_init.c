/**
 * @file    rtc_init.c
 * @brief   On-chip Real-Time Clock (RTC) initialization for LPC2148 / LPC2129.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Initializes and enables the internal RTC according to target CPU.
 */
void init_rtc(void) {   /* Begin Real-Time Clock initialization         */
#if (CPU == LPC2129)    /* Conditional compile branch for LPC2129 MCU   */
  CCR = (1 << CLK_RES); /* Reset Clock Tick Counter via CCR bit 1       */
  PREINT = PRE_INT;     /* Load integer prescaler derived from PCLK     */
  PREFRAC = PRE_FRACK;  /* Load fractional prescaler derived from PCLK  */
  CCR = (1 << CLK_EN);  /* Enable RTC time counters via CCR bit 0       */
#elif (CPU == LPC2148)  /* Conditional compile branch for LPC2148 MCU   */
  CCR = (1 << 4) | (1 << 0); /* Set CLKSRC=1 (32.768kHz XTAL) & CLKEN=1      */
#endif                  /* End conditional CPU target selection         */
} /* End of init_rtc()                            */
