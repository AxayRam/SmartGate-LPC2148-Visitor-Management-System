#include "smart_gate.h"

/* Configure External Interrupt 1 (EINT1) on P0.14 */
void int_intrrupt(void) {
  /* Select EINT1 function on P0.14 (PINSEL0 bits 29:28 = 10) */
  PINSEL0 &= ~(3 << 28);
  PINSEL0 |= (2 << 28);

  /* Set P0.14 direction as input switch */
  IODIR0 &= ~(1 << 14);

  /* Enable VIC Channel 15 (EINT1) as IRQ */
  VICIntEnable |= (1 << 15);

  /* Assign IRQ slot 0 (enable bit 5 + channel 15 = 0x2F) and ISR address */
  VICVectCntl0 = 0x2F;
  VICVectAddr0 = (unsigned long)ext0_virq0_isr;

  /* Clear any pending EINT1 flag and set edge-sensitive triggering */
  EXTINT = (1 << 1);
  EXTMODE |= (1 << 1);
}

/* EINT1 Interrupt Service Routine: enters Admin Menu */
void ext0_virq0_isr(void) __irq {
  menu();
  EXTINT |= (1 << 1);
  VICVectAddr = 0;
}
