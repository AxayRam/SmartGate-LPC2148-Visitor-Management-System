/**
 * @file    lcd_init.h
 * @brief   Declarations for 8-bit 16x2 character LCD (JHD 162A) driver.
 */

#ifndef LCD_INIT_H /* Include guard: prevent multiple inclusion    */
#define LCD_INIT_H /* Define LCD_INIT_H guard macro                */

/*----------------------------------------------------------------------------
 * 16x2 Character LCD Function Prototypes
 *----------------------------------------------------------------------------*/
void lcd_init(void); /* Prototype: initialize LCD in 8-bit, 2-line   */
void lcd_cmd(unsigned char cmd); /* Prototype: send 8-bit command byte (RS=0) */
void lcd_data(unsigned char data); /* Prototype: send 8-bit ASCII byte (RS=1) */
void lcd_str(const char *ptr); /* Prototype: display null-terminated string */
void lcd_int_num(int num); /* Prototype: display signed integer on LCD     */
void lcd_float_num(float num,
                   int frac); /* Prototype: display float with frac decimals  */

#endif /* LCD_INIT_H */ /* End of LCD_INIT_H include guard              */
