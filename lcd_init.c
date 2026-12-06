/**
 *    lcd_init.c
 *    8-bit parallel 16x2 Character LCD (JHD 162A) driver for LPC2148.
 *
 * Pin connections:
 *   D0 - D7 -> P0.16 - P0.23 (GPIO outputs, 8-bit data bus)
 *   RS      -> P0.8  (0 = Command, 1 = Data)
 *   EN      -> P0.9  (High-to-Low latch pulse)
 *   RW      -> GND   (Write-only mode)
 */

#include "smart_gate.h"

/**
 *  Initializes LCD GPIO pins and executes the HD44780 8-bit reset sequence.
 */
void lcd_init(void) {
  PINSEL1 &= ~(0xFFFFUL << 0); /* Configure P0.16-P0.23 as GPIO            */
  PINSEL0 &= ~(0xFUL << 16);   /* Configure P0.8 (RS) and P0.9 (EN) as GPIO*/
  IODIR0 |= (0xFF << 16);      /* Set data pins P0.16-P0.23 as outputs     */
  IODIR0 |= (0x3 << 8);        /* Set RS (P0.8) & EN (P0.9) as outputs     */

  delay_ms(20);  /* Power-on LCD stabilization delay (>15ms) */
  lcd_cmd(0x30); /* HD44780 reset step 1                     */
  delay_ms(5);
  lcd_cmd(0x30); /* HD44780 reset step 2                     */
  delay_us(160);
  lcd_cmd(0x30); /* HD44780 reset step 3                     */
  delay_us(160);

  lcd_cmd(0x38); /* Function set: 8-bit, 2 lines, 5x7 matrix */
  lcd_cmd(0x10); /* Cursor shift                             */
  lcd_cmd(0x01); /* Clear display and return cursor home     */
  lcd_cmd(0x06); /* Entry mode: auto-increment cursor right  */
  lcd_cmd(0x0f); /* Display ON, cursor ON, cursor blink ON   */
}

/**
 *  Sends an 8-bit instruction command to the LCD (RS = 0).
 *  cmd Command byte (e.g., 0x01 clear, 0x80 line 1, 0xC0 line 2).
 */
void lcd_cmd(unsigned char cmd) {
  IOCLR0 = (0xFF << 16) | (0x3 << 8); /* RS=0, EN=0, clear previous data bus  */
  IOSET0 = ((unsigned long)cmd << 16); /* Place command byte onto P0.16-P0.23 */
  IOSET0 = (1 << 9); /* Pulse EN HIGH                        */
  delay_us(1);       /* Enable pulse width hold              */
  IOCLR0 = (1 << 9); /* Latch command on EN falling edge     */
  delay_ms(2);       /* Wait for LCD command execution       */
}

/**
 *  Writes a single 8-bit ASCII character to the LCD (RS = 1).
 *  data ASCII byte to display at current cursor position.
 */
void lcd_data(unsigned char data) {
  IOCLR0 = (0xFF << 16) | (0x3 << 8); /* EN=0, clear data bus     */
  IOSET0 = (1 << 8) | ((unsigned long)data << 16); /* RS=1, drive data byte */
  IOSET0 = (1 << 9); /* Pulse EN HIGH            */
  delay_us(1);       /* Enable pulse width hold  */
  IOCLR0 = (1 << 9); /* Latch data on EN falling */
  delay_ms(2);       /* Wait for LCD data write  */
}

/**
 *  Displays a null-terminated string on the LCD.
 *  ptr Pointer to null-terminated C string.
 */
void lcd_str(const char *ptr) {
  while ((*ptr) != '\0') { /* Loop until null terminator               */
    lcd_data((unsigned char)*ptr++); /* Send each character sequentially */
  }
}

/**
 *  Displays a signed decimal integer on the LCD.
 *  num Integer value to display (supports 0 and negative values).
 */
void lcd_int_num(int num) {
  char n[8]; /* Buffer for reversed ASCII digits         */
  int i = 0;

  if (num == 0) { /* Handle zero explicitly                   */
    lcd_data('0');
    return;
  }
  if (num < 0) { /* Print '-' sign and negate negative input */
    lcd_data('-');
    num = -num;
  }
  while (num) { /* Extract digits from least to most sig.   */
    int temp = num % 10;
    n[i] = (char)(temp + 48); /* Convert digit to ASCII ('0' = 48)        */
    num /= 10;
    i++;
  }
  for (--i; i >= 0; i--) { /* Print digits in proper MSB-to-LSB order  */
    lcd_data((unsigned char)n[i]);
  }
}

/**
 *  Displays a floating-point number with a fixed number of decimals.
 *  num  Floating-point value to display.
 *  frac Number of fractional digits to print after the decimal point.
 */
void lcd_float_num(float num, int frac) {
  int inte;    /* Integer portion of num                   */
  int temp;    /* Current extracted fractional digit       */
  float frac1; /* Remaining fractional portion             */

  if (num < 0) { /* Print '-' sign for negative floats       */
    lcd_data('-');
    num = -num;
  }
  inte = (int)num;           /* Extract integer part                     */
  frac1 = num - (float)inte; /* Extract fractional part                  */

  lcd_int_num(inte); /* Display integer digits                   */
  lcd_data('.');     /* Display decimal point                    */
  while (frac) {     /* Extract requested decimal digits         */
    frac1 *= 10;
    temp = (int)frac1;
    lcd_data((unsigned char)(temp + 48));
    frac1 -= (float)temp;
    frac--;
  }
}
