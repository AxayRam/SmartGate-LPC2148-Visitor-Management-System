#ifndef SMART_GATE_H
#define SMART_GATE_H

/*----------------------------------------------------------------------------
 * Standard and Project Header Includes
 *----------------------------------------------------------------------------*/
#include <LPC21xx.h>
#include <string.h>

#include "admin_mode.h"
#include "delay.h"
#include "entry_mode.h"
#include "exit_mode.h"
#include "intrupt_inti.h" /* Fixed header filename mismatch (was int_intt.h) */
#include "keypad.h"
#include "lcd_init.h"
#include "rtc_init.h"
#include "uart.h"

/*----------------------------------------------------------------------------
 * Entry Record Structure and Shared Globals
 *----------------------------------------------------------------------------*/
typedef struct data {
  int odate;
  int omonth;
  int oyear;
  int osec;
  int omin;
  int ohour;
  char ID[7];
} old1;

extern int l;
extern old1 old[10];

void send_time_date(void);

/*----------------------------------------------------------------------------
 * Clock & RTC Configuration
 *----------------------------------------------------------------------------*/
#define CCLK 12000000
#define PLL (CCLK * 5)
#define PCLK (PLL / 4)
#define PRE_INT (((int)(PCLK / 32768)) - 1)
#define PRE_FRACK (PCLK - ((PRE_INT + 1) * 32768))

/* CPU Selection */
#define LPC2129 0 /* Fixed typo (was LCP2129) */
#define LPC2148 1
#define CPU LPC2148

/* RTC CCR Register Bits */
#define CLK_RES 1
#define CLK_EN 0

/*----------------------------------------------------------------------------
 * External Interrupt Configuration
 *----------------------------------------------------------------------------*/
#define EINT0_FUN 1
#define EINT0_DIR 0

/*----------------------------------------------------------------------------
 * UART0 Configuration
 *----------------------------------------------------------------------------*/
#define UART_BAUD 9600
#define UART_DIVISIOR (PCLK / (16 * UART_BAUD))

/* Pin Functionality for UART0 */
#define UART_TX_FUNCTION 1 /* P0.0 -> TXD0 (bits 1:0 = 01) */
#define UART_RX_FUNCTION 1 /* P0.1 -> RXD0 (bits 3:2 = 01) */

/* U0LCR Register Bits */
#define WRD_LEN_8 3 /* 8-bit word length */
#define DLAB_BIT 7  /* Divisor Latch Access Bit */

/* U0LSR Register Bits */
#define DR 0       /* Data Ready */
#define TEMT_BIT 6 /* Transmitter Empty */

#endif /* SMART_GATE_H */
