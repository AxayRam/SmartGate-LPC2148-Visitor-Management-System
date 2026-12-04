#include "smart_gate.h"

/* Initialize UART0 at configured baud rate (8N1) */
void UART_init(void) {
  /* Select TXD0 (P0.0) and RXD0 (P0.1) functions */
  PINSEL0 &= ~(0xF << 0);
  PINSEL0 |= ((1 << 0) | (1 << 2));

  /* Configure 8-bit word length */
  U0LCR |= (WRD_LEN_8 << 0);

  /* Unlock DLAB and load baud rate divisor into DLL and DLM */
  U0LCR |= (1 << DLAB_BIT);
  U0DLL = UART_DIVISIOR;
  U0DLM = UART_DIVISIOR >> 8;

  /* Lock DLAB */
  U0LCR &= ~(1 << DLAB_BIT);
}

/* Transmit a single character over UART0 */
void UART0_Char(char ch) {
  U0THR = ch;
  while (((U0LSR >> TEMT_BIT) & 1) == 0)
    ;
}

/* Transmit a null-terminated string over UART0 */
void UART0_TXByte(const char *sbyte) {
  while (*sbyte) {
    U0THR = *sbyte;
    while (((U0LSR >> TEMT_BIT) & 1) == 0)
      ;
    sbyte++;
  }
}

/* Receive a single character from UART0 (blocking) */
unsigned char UART0_RXByte(void) {
  while (((U0LSR >> DR) & 1) == 0)
    ;
  return U0RBR;
}
