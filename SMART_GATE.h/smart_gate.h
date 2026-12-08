/**
 * @file    smart_gate.h
 * @brief   Master header file for the SmartGate LPC2148 Visitor Management
 * System.
 */

#ifndef SMART_GATE_H /* Include guard: prevent multiple inclusion    */
#define SMART_GATE_H /* Define SMART_GATE_H guard macro              */

/*----------------------------------------------------------------------------
 * Standard and Project Header Includes
 *----------------------------------------------------------------------------*/
#include <LPC21xx.h> /* Include NXP LPC21xx SFR register definitions */
#include <string.h>  /* Include C string functions (strcmp, strcpy)  */

#include "admin_mode.h"   /* Include Administrator mode & RTC prototypes  */
#include "delay.h"        /* Include software delay function prototypes   */
#include "entry_mode.h"   /* Include Visitor Entry mode prototypes        */
#include "exit_mode.h"    /* Include Visitor Exit mode prototypes         */
#include "intrupt_inti.h" /* Include EINT1 & VIC interrupt prototypes     */
#include "keypad.h"       /* Include 4x4 matrix keypad prototypes         */
#include "lcd_init.h"     /* Include 16x2 LCD driver prototypes           */
#include "rtc_init.h"     /* Include Real-Time Clock init prototype       */
#include "uart.h"         /* Include UART0 serial driver prototypes       */

/*----------------------------------------------------------------------------
 * Visitor Entry Record Structure and Shared Global Declarations
 *----------------------------------------------------------------------------*/

/**
 * @struct data (aliased as old1)
 * @brief  Holds entry timestamp and ID for an active visitor inside the gate.
 */
typedef struct data { /* Begin visitor entry record struct definition */
  int odate;          /* Store entry day of month (1 - 31)            */
  int omonth;         /* Store entry month (1 - 12)                   */
  int oyear;          /* Store entry year (2000 - 2099)               */
  int osec;           /* Store entry second (0 - 59)                  */
  int omin;           /* Store entry minute (0 - 59)                  */
  int ohour;          /* Store entry hour (0 - 23)                    */
  char ID[7];         /* Store 6-character ID plus '\0' terminator    */
} old1;               /* Typedef alias 'old1' for struct data         */

extern int l;        /* Global active visitor occupancy count (0-10) */
extern old1 old[10]; /* Global RAM array for up to 10 inside visitors*/

void send_time_date(void); /* Prototype: send RTC TIME/DATE/DAY via UART0  */

/*----------------------------------------------------------------------------
 * System Clock, PLL & RTC Prescaler Configuration
 *----------------------------------------------------------------------------*/
#define CCLK 12000000  /* External crystal oscillator frequency = 12MHz*/
#define PLL (CCLK * 5) /* PLL-multiplied CPU clock = 60 MHz            */
#define PCLK (PLL / 4) /* Peripheral bus clock (VPB) = 15 MHz          */
#define PRE_INT                                                                \
  (((int)(PCLK / 32768)) - 1) /* Integer RTC prescaler from PCLK          */
#define PRE_FRACK                                                              \
  (PCLK - ((PRE_INT + 1) * 32768)) /* Fractional RTC prescaler          */

/* Target Microcontroller Selection */
#define LPC2129 0   /* Constant ID 0 representing NXP LPC2129 MCU   */
#define LPC2148 1   /* Constant ID 1 representing NXP LPC2148 MCU   */
#define CPU LPC2148 /* Select LPC2148 as the active target MCU      */

/* RTC Clock Control Register (CCR) Bit Positions */
#define CLK_RES 1 /* CCR bit 1: CTCRST (Clock Tick Counter Reset) */
#define CLK_EN 0  /* CCR bit 0: CLKEN (RTC Clock Enable)          */

/*----------------------------------------------------------------------------
 * External Interrupt Configuration
 *----------------------------------------------------------------------------*/
#define EINT0_FUN 1 /* Alternate function index for external IRQ    */
#define EINT0_DIR 0 /* GPIO direction 0 = input pin                 */

/*----------------------------------------------------------------------------
 * UART0 Serial Communication Configuration (9600 Baud, 8N1)
 *----------------------------------------------------------------------------*/
#define UART_BAUD 9600 /* Desired UART0 baud rate = 9600 bps           */
#define UART_DIVISIOR                                                          \
  (PCLK / (16 * UART_BAUD)) /* 16-bit UART0 baud divisor = 97       */

/* Pin Functionality for UART0 */
#define UART_TX_FUNCTION 1 /* P0.0 -> TXD0 alternate function 1 (bits 1:0) */
#define UART_RX_FUNCTION 1 /* P0.1 -> RXD0 alternate function 1 (bits 3:2) */

/* U0LCR Register Bits */
#define WRD_LEN_8 3 /* Bits 1:0 = 11 -> 8-bit data frame length     */
#define DLAB_BIT 7  /* Bit 7 = Divisor Latch Access Bit             */

/* U0LSR Register Bits */
#define DR 0       /* Bit 0 = Receiver Data Ready flag             */
#define TEMT_BIT 6 /* Bit 6 = Transmitter Empty flag               */

#endif /* SMART_GATE_H */ /* End of SMART_GATE_H include guard            */
