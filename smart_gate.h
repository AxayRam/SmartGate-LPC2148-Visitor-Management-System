/**
 *     smart_gate.h
 *    Master header file for the SmartGate LPC2148 Visitor Management System.
 *
 * Centralizes standard and peripheral header includes, visitor record data
 * structures, system clock / PLL / RTC prescaler macros, external interrupt
 * constants, and UART0 configuration definitions.
 */

#ifndef SMART_GATE_H
#define SMART_GATE_H

/*----------------------------------------------------------------------------
 * Standard and Project Header Includes
 *----------------------------------------------------------------------------*/
#include <LPC21xx.h> /* NXP LPC21xx SFR (Special Function Register) definitions */
#include <string.h> /* Standard C string utilities (strcmp, strcpy, memmove)  */

#include "admin_mode.h" /* Password-protected Administrator RTC menu prototypes   */
#include "delay.h" /* Software microsecond, millisecond, and second delays   */
#include "entry_mode.h" /* Visitor entry validation and logging prototypes        */
#include "exit_mode.h" /* Visitor exit, duration math, and logging prototypes    */
#include "intrupt_inti.h" /* EINT1 (P0.14) and VIC Channel 15 setup & ISR           */
#include "keypad.h" /* 4x4 matrix keypad initialization and scanning          */
#include "lcd_init.h" /* 8-bit 16x2 character LCD (JHD 162A) driver             */
#include "rtc_init.h" /* On-chip Real-Time Clock initialization                 */
#include "uart.h" /* UART0 (9600 baud, 8N1) serial audit logging driver     */

/*----------------------------------------------------------------------------
 * Visitor Entry Record Structure and Shared Global Declarations
 *----------------------------------------------------------------------------*/

/**
 *  data (aliased as old1)
 *   Holds entry timestamp and ID for an active visitor inside the gate.
 */
typedef struct data {
  int odate;  /* Entry day of month (1 - 31) from RTC DOM register      */
  int omonth; /* Entry month (1 - 12) from RTC MONTH register           */
  int oyear;  /* Entry year (2000 - 2099) from RTC YEAR register        */
  int osec;   /* Entry second (0 - 59) from RTC SEC register            */
  int omin;   /* Entry minute (0 - 59) from RTC MIN register            */
  int ohour;  /* Entry hour (0 - 23) from RTC HOUR register             */
  char ID[7]; /* Null-terminated 6-character Visitor ID (e.g. "A26BC0") */
} old1;

extern int l; /* Current count of visitors inside the gate (0 - 10)     */
extern old1 old[10]; /* RAM table storing up to 10 active inside visitors */

/**
 *  Transmits the current RTC TIME, DATE, and DAY over UART0.
 */
void send_time_date(void);

/*----------------------------------------------------------------------------
 * System Clock, PLL & RTC Prescaler Configuration
 *----------------------------------------------------------------------------*/
#define CCLK                                                                   \
  12000000 /* External crystal oscillator frequency = 12 MHz         */
#define PLL                                                                    \
  (CCLK * 5) /* PLL multiplied CPU clock frequency    = 60 MHz         */
#define PCLK                                                                   \
  (PLL / 4) /* VPB peripheral clock frequency        = 15 MHz         */

/* Integer and fractional RTC prescalers (used when clocking RTC from PCLK)  */
#define PRE_INT (((int)(PCLK / 32768)) - 1)
#define PRE_FRACK (PCLK - ((PRE_INT + 1) * 32768))

/* Target Microcontroller Selection for Conditional RTC Setup */
#define LPC2129 0   /* Select 0 for LPC2129 (PCLK-prescaled RTC)              */
#define LPC2148 1   /* Select 1 for LPC2148 (external 32.768 kHz RTC crystal) */
#define CPU LPC2148 /* Active target microcontroller */

/* RTC Clock Control Register (CCR) Bit Positions */
#define CLK_RES 1 /* CCR Bit 1: CTCRST (Clock Tick Counter Reset)           */
#define CLK_EN 0  /* CCR Bit 0: CLKEN  (Clock Enable)                       */

/*----------------------------------------------------------------------------
 * External Interrupt Pin Configuration Macros
 *----------------------------------------------------------------------------*/
#define EINT0_FUN 1 /* Alternate function selector for external interrupt */
#define EINT0_DIR 0 /* Input direction bit value */

/*----------------------------------------------------------------------------
 * UART0 Serial Communication Configuration (9600 Baud, 8N1)
 *----------------------------------------------------------------------------*/
#define UART_BAUD                                                              \
  9600 /* Target UART0 baud rate in bits per second              */
#define UART_DIVISIOR                                                          \
  (PCLK / (16 * UART_BAUD)) /* 16-bit divisor = 97 at 15MHz */

/* PINSEL0 Function Values for UART0 on P0.0 (TXD0) and P0.1 (RXD0) */
#define UART_TX_FUNCTION                                                       \
  1 /* P0.0 -> TXD0 (PINSEL0 bits 1:0 = 01)                   */
#define UART_RX_FUNCTION                                                       \
  1 /* P0.1 -> RXD0 (PINSEL0 bits 3:2 = 01)                   */

/* UART0 Line Control Register (U0LCR) Bit Definitions */
#define WRD_LEN_8 3 /* Bits 1:0 = 11 -> 8-bit character word length */
#define DLAB_BIT 7  /* Bit 7 = Divisor Latch Access Bit (1=DLL/DLM,            \
                       0=THR/RBR)*/

/* UART0 Line Status Register (U0LSR) Bit Positions */
#define DR 0       /* Bit 0 = Receiver Data Ready (1 when U0RBR holds byte)  */
#define TEMT_BIT 6 /* Bit 6 = Transmitter Empty (1 when TX shift reg empty) */

#endif /* SMART_GATE_H */
