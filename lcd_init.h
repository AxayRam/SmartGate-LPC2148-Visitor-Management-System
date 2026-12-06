/**
 *     lcd_init.h
 *    Declarations for 8-bit 16x2 character LCD (JHD 162A) driver.
 */

#ifndef LCD_INIT_H
#define LCD_INIT_H

/*----------------------------------------------------------------------------
 * 16x2 Character LCD Function Prototypes
 *----------------------------------------------------------------------------*/
void lcd_init(void);               /* Initialize LCD in 8-bit, 2-line mode */
void lcd_cmd(unsigned char cmd);   /* Send 8-bit command byte (RS = 0)     */
void lcd_data(unsigned char data); /* Send 8-bit ASCII character (RS = 1)  */
void lcd_str(const char *ptr);     /* Print null-terminated string         */
void lcd_int_num(int num);         /* Print signed decimal integer         */
void lcd_float_num(float num, int frac); /* Print floating-point number */

#endif /* LCD_INIT_H */
