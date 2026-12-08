/**
 * @file    intrupt_inti.h
 * @brief   Declarations for External Interrupt 1 (EINT1) setup and ISR.
 */

#ifndef INTRUPT_INTI_H /* Include guard: prevent multiple inclusion    */
#define INTRUPT_INTI_H /* Define INTRUPT_INTI_H guard macro            */

/*----------------------------------------------------------------------------
 * External Interrupt (EINT1) Initialization and ISR Prototypes
 *----------------------------------------------------------------------------*/
void ext0_virq0_isr(
    void) __irq;         /* Prototype: EINT1 IRQ handler for Admin Mode  */
void int_intrrupt(void); /* Prototype: configure P0.14 EINT1 & VIC Ch.15 */

#endif /* INTRUPT_INTI_H */ /* End of INTRUPT_INTI_H include guard          */
