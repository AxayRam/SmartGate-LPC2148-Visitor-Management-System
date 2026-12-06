/**
 *     intrupt_inti.h
 *    Declarations for External Interrupt 1 (EINT1) setup and ISR.
 */

#ifndef INTRUPT_INTI_H
#define INTRUPT_INTI_H

/*----------------------------------------------------------------------------
 * External Interrupt (EINT1) Initialization and ISR Prototypes
 *----------------------------------------------------------------------------*/

/**
 *  EINT1 Interrupt Service Routine triggered by SW3 on P0.14.
 */
void ext0_virq0_isr(void) __irq;

/**
 *  Configures P0.14 as falling-edge EINT1 mapped to VIC Channel 15.
 */
void int_intrrupt(void);

#endif /* INTRUPT_INTI_H */
