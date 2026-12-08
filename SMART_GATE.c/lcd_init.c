/**
 * @file    lcd_init.c
 * @brief   8-bit parallel 16x2 Character LCD (JHD 162A) driver for LPC2148.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Initializes LCD GPIO pins and executes the HD44780 8-bit reset
 * sequence.
 */
void lcd_init(void) { /* Begin 16x2 LCD initialization routine        */
  PINSEL1 &= ~(0xFFFFUL << 0); /* Configure P0.16-P0.23 as GPIO in PINSEL1 */
  PINSEL0 &= ~(0xFUL << 16); /* Configure P0.8 (RS) & P0.9 (EN) as GPIO      */
  IODIR0 |= (0xFF << 16);    /* Set LCD data pins P0.16-P0.23 as outputs     */
  IODIR0 |= (0x3 << 8);      /* Set LCD control pins P0.8 & P0.9 as outputs  */

  delay_ms(20);  /* Wait >15 ms for LCD power-on stabilization   */
  lcd_cmd(0x30); /* Send HD44780 8-bit initialization step 1     */
  delay_ms(5);   /* Wait >4.1 ms per HD44780 reset datasheet     */
  lcd_cmd(0x30); /* Send HD44780 8-bit initialization step 2     */
  delay_us(160); /* Wait >100 us per HD44780 reset datasheet     */
  lcd_cmd(0x30); /* Send HD44780 8-bit initialization step 3     */
  delay_us(160); /* Wait 160 us before function set              */

  lcd_cmd(0x38); /* Function set: 8-bit bus, 2 lines, 5x7 font   */
  lcd_cmd(0x10); /* Cursor shift instruction                     */
  lcd_cmd(0x01); /* Clear display RAM and home cursor            */
  lcd_cmd(0x06); /* Entry mode: increment cursor left-to-right   */
  lcd_cmd(0x0f); /* Display ON, underline cursor ON, blink ON    */
} /* End of lcd_init()                            */

/**
 * @brief Sends an 8-bit instruction command to the LCD (RS = 0).
 * @param cmd Command byte (e.g., 0x01 clear, 0x80 line 1, 0xC0 line 2).
 */
void lcd_cmd(unsigned char cmd) { /* Begin LCD command write function */
  IOCLR0 =
      (0xFF << 16) | (0x3 << 8); /* Clear D0-D7, set RS=0 (command) and EN=0 */
  IOSET0 = ((unsigned long)cmd
            << 16);  /* Drive 8-bit command byte onto P0.16-P0.23    */
  IOSET0 = (1 << 9); /* Set EN (P0.9) HIGH to start latch pulse      */
  delay_us(1);       /* Hold EN HIGH for 1 us enable pulse width     */
  IOCLR0 = (1 << 9); /* Pull EN (P0.9) LOW to latch command into LCD */
  delay_ms(2);       /* Wait 2 ms for LCD to execute command         */
} /* End of lcd_cmd()                             */

/**
 * @brief Writes a single 8-bit ASCII character to the LCD (RS = 1).
 * @param data ASCII byte to display at current cursor position.
 */
void lcd_data(
    unsigned char data) { /* Begin LCD character data write function      */
  IOCLR0 = (0xFF << 16) | (0x3 << 8); /* Clear D0-D7, RS, and EN pins */
  IOSET0 = (1 << 8) | ((unsigned long)data
                       << 16); /* Set RS=1 (data) & drive byte on bus */
  IOSET0 = (1 << 9); /* Set EN (P0.9) HIGH to start latch pulse      */
  delay_us(1);       /* Hold EN HIGH for 1 us enable pulse width     */
  IOCLR0 = (1 << 9); /* Pull EN (P0.9) LOW to latch character byte   */
  delay_ms(2);       /* Wait 2 ms for LCD data write completion      */
} /* End of lcd_data()                            */

/**
 * @brief Displays a null-terminated string on the LCD.
 * @param ptr Pointer to null-terminated C string.
 */
void lcd_str(const char *ptr) { /* Begin LCD string print function */
  while ((*ptr) != '\0') { /* Loop while current character is not '\0'     */
    lcd_data((
        unsigned char)*ptr++); /* Write current character and advance pointer */
  } /* End string character loop                    */
} /* End of lcd_str()                             */

/**
 * @brief Displays a signed decimal integer on the LCD.
 * @param num Integer value to display.
 */
void lcd_int_num(int num) { /* Begin LCD signed integer print function      */
  char n[8];                /* Buffer to hold reversed ASCII digits         */
  int i = 0;                /* Digit count / buffer index                   */

  if (num == 0) {  /* Check special case where input is zero       */
    lcd_data('0'); /* Display literal '0' character                */
    return;        /* Exit function immediately                    */
  } /* End zero check                               */
  if (num < 0) {   /* Check if input integer is negative           */
    lcd_data('-'); /* Display minus sign on LCD                    */
    num = -num;    /* Convert number to positive magnitude         */
  } /* End negative check                           */
  while (num) {               /* Extract digits from least to most sig.       */
    int temp = num % 10;      /* Isolate least significant decimal digit      */
    n[i] = (char)(temp + 48); /* Convert digit (0-9) to ASCII ('0' = 48)      */
    num /= 10;                /* Drop extracted least significant digit       */
    i++;                      /* Increment digit buffer index                 */
  } /* End digit extraction loop                    */
  for (--i; i >= 0; i--) { /* Print digits in reverse (MSB-to-LSB order)   */
    lcd_data((unsigned char)n[i]); /* Send next ASCII digit to LCD */
  } /* End digit print loop                         */
} /* End of lcd_int_num()                         */

/**
 * @brief Displays a floating-point number with a fixed number of decimals.
 * @param num  Floating-point value to display.
 * @param frac Number of fractional digits to display after the decimal point.
 */
void lcd_float_num(float num,
                   int frac) { /* Begin LCD floating-point print function */
  int inte;    /* Integer part of the float                    */
  int temp;    /* Single extracted fractional digit            */
  float frac1; /* Remaining fractional value                   */

  if (num < 0) {   /* Check if float value is negative             */
    lcd_data('-'); /* Display minus sign                           */
    num = -num;    /* Convert float to positive magnitude          */
  } /* End negative float check                     */
  inte = (int)num;           /* Truncate float to get integer portion        */
  frac1 = num - (float)inte; /* Subtract integer part to isolate fraction    */

  lcd_int_num(inte);   /* Display integer portion on LCD               */
  lcd_data('.');       /* Display decimal point character              */
  while (frac) {       /* Loop for requested number of decimal digits  */
    frac1 *= 10;       /* Shift next fractional digit left of decimal  */
    temp = (int)frac1; /* Extract integer digit (0-9)                  */
    lcd_data(
        (unsigned char)(temp +
                        48)); /* Convert digit to ASCII and display on LCD    */
    frac1 -= (float)temp;     /* Remove extracted digit from fraction         */
    frac--;                   /* Decrement remaining decimal digit count      */
  } /* End fractional digit loop                    */
} /* End of lcd_float_num()                       */
