#include "smart_gate.h"

/* Initialize 16x2 LCD in 8-bit mode (Data: P0.16-P0.23, RS: P0.8, EN: P0.9) */
void lcd_init(void) {
  PINSEL1 &= ~(0xFFFFUL << 0); /* P0.16-P0.23 = GPIO */
  PINSEL0 &= ~(0xFUL << 16);   /* P0.8, P0.9 = GPIO */
  IODIR0 |= (0xFF << 16);      /* Data pins as output */
  IODIR0 |= (0x3 << 8);        /* RS and EN as output */

  delay_ms(20);
  lcd_cmd(0x30);
  delay_ms(5);
  lcd_cmd(0x30);
  delay_us(160);
  lcd_cmd(0x30);
  delay_us(160);

  lcd_cmd(0x38); /* 8-bit, 2 lines, 5x7 font */
  lcd_cmd(0x10); /* Cursor shift */
  lcd_cmd(0x01); /* Clear display */
  lcd_cmd(0x06); /* Entry mode: increment cursor */
  lcd_cmd(0x0f); /* Display ON, cursor ON, blink ON */
}

/* Send command byte to LCD */
void lcd_cmd(unsigned char cmd) {
  IOCLR0 = (0xFF << 16) | (0x3 << 8);  /* RS=0, EN=0, clear data */
  IOSET0 = ((unsigned long)cmd << 16); /* Write command byte */
  IOSET0 = (1 << 9);                   /* EN HIGH */
  delay_us(1);
  IOCLR0 = (1 << 9); /* EN LOW */
  delay_ms(2);
}

/* Send data byte to LCD */
void lcd_data(unsigned char data) {
  IOCLR0 = (0xFF << 16) | (0x3 << 8);              /* EN=0, clear data */
  IOSET0 = (1 << 8) | ((unsigned long)data << 16); /* RS=1, write data byte */
  IOSET0 = (1 << 9);                               /* EN HIGH */
  delay_us(1);
  IOCLR0 = (1 << 9); /* EN LOW */
  delay_ms(2);
}

/* Display a null-terminated string on LCD */
void lcd_str(const char *ptr) {
  while ((*ptr) != '\0') {
    lcd_data((unsigned char)*ptr++);
  }
}

/* Display a signed integer on LCD */
void lcd_int_num(int num) {
  char n[8];
  int i = 0;

  if (num == 0) {
    lcd_data('0');
    return;
  }
  if (num < 0) {
    lcd_data('-');
    num = -num;
  }
  while (num) {
    int temp = num % 10;
    n[i] = (char)(temp + 48);
    num /= 10;
    i++;
  }
  for (--i; i >= 0; i--) {
    lcd_data((unsigned char)n[i]);
  }
}

/* Display a floating-point number with 'frac' decimal digits on LCD */
void lcd_float_num(float num, int frac) {
  int inte, temp;
  float frac1;

  if (num < 0) {
    lcd_data('-');
    num = -num;
  }
  inte = (int)num;
  frac1 = num - (float)inte;

  lcd_int_num(inte);
  lcd_data('.');
  while (frac) {
    frac1 *= 10;
    temp = (int)frac1;
    lcd_data((unsigned char)(temp + 48));
    frac1 -= (float)temp;
    frac--;
  }
}
