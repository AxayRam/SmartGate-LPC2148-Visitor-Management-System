/**
 * @file    intrupt_inti.c
 * @brief   External Interrupt 1 (EINT1) configuration and ISR for Admin Mode.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Configures P0.14 as falling-edge EINT1 mapped to VIC IRQ Slot 0.
 */
void int_intrrupt(void) { /* Begin EINT1 & VIC initialization function    */
  PINSEL0 &= ~(3 << 28);  /* Clear P0.14 function bits 29:28 in PINSEL0   */
  PINSEL0 |= (2 << 28);   /* Set bits 29:28 = 10 to select EINT1 on P0.14 */

  IODIR0 &= ~(1 << 14); /* Set P0.14 direction bit 14 = 0 (input pin)   */

  VICIntEnable |= (1 << 15); /* Enable VIC Channel 15 (EINT1) as IRQ         */

  VICVectCntl0 = 0x2F; /* Enable Slot 0 (bit 5=1) + Channel 15 (0x0F)  */
  VICVectAddr0 =
      (unsigned long)ext0_virq0_isr; /* Load ISR address into VIC Slot 0 */

  EXTINT = (1 << 1);   /* Clear any pending EINT1 flag (write 1 bit 1) */
  EXTMODE |= (1 << 1); /* Set EINT1 to edge-sensitive (falling-edge)   */
} /* End of int_intrrupt()                        */

/**
 * @brief EINT1 Interrupt Service Routine: enters password-protected Admin Mode.
 */
void ext0_virq0_isr(void) __irq { /* Begin hardware IRQ ISR for EINT1 (SW3) */
  menu();             /* Call Admin Mode menu for RTC configuration   */
  EXTINT |= (1 << 1); /* Clear EINT1 interrupt flag before exiting    */
  VICVectAddr = 0;    /* Signal end-of-interrupt to VIC hardware      */
} /* End of ext0_virq0_isr()                      */
