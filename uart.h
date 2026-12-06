/**
 *   uart.h
 *   Declarations for UART0 serial communication driver (9600 baud, 8N1).
 */

#ifndef UART_H
#define UART_H

/*----------------------------------------------------------------------------
 * UART0 Serial Driver Prototypes
 *----------------------------------------------------------------------------*/
void UART_init(void); /* Configure P0.0/P0.1 for UART0 at 9600 8N1  */
void UART0_TXByte(const char *sbyte); /* Transmit a null-terminated string */
unsigned char UART0_RXByte(void); /* Receive one byte (blocking until DR = 1) */
void UART0_Char(char ch); /* Transmit a single ASCII character          */

#endif /* UART_H */
