#ifndef UART_H
#define UART_H

/* UART0 Driver Prototypes */
void UART_init(void);
void UART0_TXByte(const char *sbyte);
unsigned char UART0_RXByte(void);
void UART0_Char(char ch);

#endif /* UART_H */
