/**
 * @file    uart.c
 * @brief   UART0 serial driver for LPC2148 (9600 baud, 8N1) audit logging.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Configures P0.0/P0.1 as UART0 pins and sets 9600 baud, 8N1 framing.
 */
void UART_init(void) {    /* Begin UART0 peripheral initialization        */
  PINSEL0 &= ~(0xF << 0); /* Clear bits 3:0 in PINSEL0 for P0.0 & P0.1    */
  PINSEL0 |=
      ((1 << 0) | (1 << 2)); /* Select TXD0 on P0.0 (01) & RXD0 on P0.1 (01) */

  U0LCR |= (WRD_LEN_8 << 0); /* Set bits 1:0 = 11 for 8-bit, no parity, 1SB  */

  U0LCR |= (1 << DLAB_BIT);   /* Set DLAB=1 to unlock U0DLL & U0DLM registers */
  U0DLL = UART_DIVISIOR;      /* Load lower byte of baud divisor (97 = 0x61)  */
  U0DLM = UART_DIVISIOR >> 8; /* Load upper byte of baud divisor (0 = 0x00)   */

  U0LCR &= ~(1 << DLAB_BIT); /* Clear DLAB=0 to switch back to U0THR/U0RBR   */
} /* End of UART_init()                           */

/**
 * @brief Transmits a single ASCII character over UART0 (blocking until TEMT=1).
 * @param ch Character to send.
 */
void UART0_Char(char ch) { /* Begin single-character UART0 transmit        */
  U0THR = ch;              /* Load byte into UART0 Transmit Holding Reg    */
  while (((U0LSR >> TEMT_BIT) & 1) ==
         0) /* Poll U0LSR bit 6 (TEMT) until TX is empty    */
    ;       /* Busy-wait until character finishes shifting  */
} /* End of UART0_Char()                          */

/**
 * @brief Transmits a null-terminated string over UART0.
 * @param sbyte Pointer to null-terminated string.
 */
void UART0_TXByte(
    const char *sbyte) { /* Begin string transmission over UART0         */
  while (*sbyte) {       /* Loop while pointed character is not '\0'     */
    U0THR = *sbyte;      /* Write current character to U0THR             */
    while (((U0LSR >> TEMT_BIT) & 1) ==
           0) /* Wait until Transmitter Empty (TEMT == 1)     */
      ;       /* Busy-wait for byte transmission completion   */
    sbyte++;  /* Advance pointer to next character in string  */
  } /* End string transmission loop                 */
} /* End of UART0_TXByte()                        */

/**
 * @brief  Receives a single byte from UART0 (blocking until Data Ready DR=1).
 * @return Received 8-bit unsigned character from U0RBR.
 */
unsigned char
UART0_RXByte(void) { /* Begin blocking single-byte UART0 receive     */
  while (((U0LSR >> DR) & 1) ==
         0)     /* Poll U0LSR bit 0 (DR) until byte arrives     */
    ;           /* Busy-wait until receive buffer has data      */
  return U0RBR; /* Read and return byte from Receive Buffer Reg */
} /* End of UART0_RXByte()                        */
