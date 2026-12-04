#ifndef LCD_INIT_H
#define LCD_INIT_H

/* 16x2 Character LCD Prototypes */
void lcd_init(void);
void lcd_cmd(unsigned char cmd);
void lcd_data(unsigned char data);
void lcd_str(const char *ptr);
void lcd_int_num(int num);
void lcd_float_num(float num, int frac);

#endif /* LCD_INIT_H */
