/**
 *     intrupt_inti.c
 *    External Interrupt 1 (EINT1) configuration and ISR for Admin Mode.
 *
 * Configures P0.14 as EINT1 (falling-edge triggered) mapped to VIC Channel 15,
 * IRQ Slot 0. Pressing SW3 triggers ext0_virq0_isr(), which enters the
 * password-protected Admin Menu and clears both EXTINT and VICVectAddr.
 */

#include "smart_gate.h"

/**
 *  Initializes EINT1 on P0.14 and binds it to VIC IRQ Slot 0.
 */
void int_intrrupt(void) {
  /* Select alternate function 2 (EINT1) on P0.14 via PINSEL0 bits 29:28 = 10 */
  PINSEL0 &= ~(3 << 28); /* Clear bits 29:28                         */
  PINSEL0 |= (2 << 28);  /* Set bits 29:28 to 10 (EINT1 function)    */

  /* Ensure P0.14 direction is configured as input (bit 14 = 0) */
  IODIR0 &= ~(1 << 14);

  /* Enable VIC Channel 15 (EINT1) as an IRQ interrupt */
  VICIntEnable |= (1 << 15);

  /* Assign IRQ Slot 0: bit 5 enables slot (0x20) + channel 15 (0x0F) = 0x2F */
  VICVectCntl0 = 0x2F;
  VICVectAddr0 = (unsigned long)ext0_virq0_isr; /* Bind ISR function address */

  /* Clear any pending EINT1 flag and select edge-sensitive falling-edge mode */
  EXTINT = (1 << 1);   /* Write 1 to bit 1 to clear EINT1 flag     */
  EXTMODE |= (1 << 1); /* Bit 1 = 1 -> edge-sensitive (falling)    */
}

/**
 *   EINT1 Interrupt Service Routine: enters password-protected Admin Mode.
 */
void ext0_virq0_isr(void) __irq {
  menu();             /* Run password-protected Admin RTC menu    */
  EXTINT |= (1 << 1); /* Clear EINT1 interrupt flag (write 1)     */
  VICVectAddr = 0;    /* Acknowledge VIC end-of-interrupt         */
}
