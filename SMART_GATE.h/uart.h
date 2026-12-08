/**
 * @file    uart.h
 * @brief   Declarations for UART0 serial communication driver (9600 baud, 8N1).
 */

#ifndef UART_H /* Include guard: prevent multiple inclusion    */
#define UART_H /* Define UART_H guard macro                    */

/*----------------------------------------------------------------------------
 * UART0 Serial Driver Prototypes
 *----------------------------------------------------------------------------*/
void UART_init(void); /* Prototype: init P0.0/P0.1 UART0 at 9600 8N1  */
void UART0_TXByte(
    const char *sbyte); /* Prototype: transmit null-terminated string   */
unsigned char UART0_RXByte(void); /* Prototype: blocking receive one byte */
void UART0_Char(char ch); /* Prototype: transmit single ASCII character   */

#endif /* UART_H */ /* End of UART_H include guard                  */
