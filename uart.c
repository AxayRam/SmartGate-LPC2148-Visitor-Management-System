/**
 *     uart.c
 *   UART0 serial driver for LPC2148 (9600 baud, 8N1) audit logging.
 *
 * Pin connections:
 *   P0.0 -> TXD0 (Transmit Data)
 *   P0.1 -> RXD0 (Receive Data)
 *
 * Baud rate divisor = PCLK / (16 * 9600) = 15,000,000 / 153,600 = 97.
 */

#include "smart_gate.h"

/**
 *  Configures P0.0/P0.1 as UART0 pins and sets 9600 baud, 8N1 framing.
 */
void UART_init(void) {
  /* Select TXD0 (P0.0 bits 1:0 = 01) and RXD0 (P0.1 bits 3:2 = 01) in PINSEL0
   */
  PINSEL0 &= ~(0xF << 0);
  PINSEL0 |= ((1 << 0) | (1 << 2));

  /* Configure 8-bit word length, 1 stop bit, no parity (8N1) in U0LCR */
  U0LCR |= (WRD_LEN_8 << 0);

  /* Set DLAB (bit 7) to unlock U0DLL/U0DLM baud-rate divisor latch registers */
  U0LCR |= (1 << DLAB_BIT);
  U0DLL = UART_DIVISIOR;      /* Load lower 8 bits of 16-bit divisor (97) */
  U0DLM = UART_DIVISIOR >> 8; /* Load upper 8 bits of 16-bit divisor (0)  */

  /* Clear DLAB (bit 7) to switch back to U0THR/U0RBR data registers */
  U0LCR &= ~(1 << DLAB_BIT);
}

/**
 *  Transmits a single ASCII character over UART0 (blocking until TEMT=1).
 *  ch Character to send.
 */
void UART0_Char(char ch) {
  U0THR = ch; /* Write character to Transmit Holding Reg  */
  while (((U0LSR >> TEMT_BIT) & 1) == 0)
    ; /* Wait until Transmitter Empty (TEMT == 1) */
}

/**
 *  Transmits a null-terminated string over UART0.
 *  sbyte Pointer to null-terminated string.
 */
void UART0_TXByte(const char *sbyte) {
  while (*sbyte) {  /* Iterate until null terminator '\0'       */
    U0THR = *sbyte; /* Write next byte into U0THR               */
    while (((U0LSR >> TEMT_BIT) & 1) == 0)
      ;      /* Wait until transmission completes        */
    sbyte++; /* Advance pointer to next character        */
  }
}

/**
 *  Receives a single byte from UART0 (blocking until Data Ready DR=1).
    Received 8-bit unsigned character from U0RBR.
 */
unsigned char UART0_RXByte(void) {
  while (((U0LSR >> DR) & 1) == 0)
    ;           /* Wait until U0RBR holds unread byte       */
  return U0RBR; /* Read and return received byte            */
}
