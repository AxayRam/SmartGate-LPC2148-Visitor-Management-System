/**
 *     smart_gate.c
 *   Main entry point for the SmartGate LPC2148 Visitor Management System.
 *
 * Handles peripheral initialization, startup banner display over LCD and UART0,
 * password-protected system boot (with 30-second lockout after 3 wrong tries),
 * live RTC idle display, and switch polling for Visitor Entry (SW1 on P1.24)
 * and Visitor Exit (SW2 on P1.25).
 */

#include "smart_gate.h"

int pass1 =
    2508; /* Predefined 4-digit system startup password stored in Flash */

/**
 *  Application entry point: boots SmartGate, authenticates operator,
 *         and continuously services Entry (SW1) and Exit (SW2) requests.
 * Never returns under normal embedded operation.
 */
int main(void) {
  int temp1 = 0; /* Accumulator for numeric password entered via keypad */
  int l1;       /* Temporary variable used to redraw '*' masks on backspace   */
  int p;        /* Countdown seconds variable for 30-second system lockout    */
  int i1 = 5;   /* Max keypad loop iterations (4 digits + '#' confirmation)   */
  char k1;      /* Character returned by keypad scan                          */
  int cnt1 = 0; /* Counter tracking consecutive failed boot password attempts */

  /*--------------------------------------------------------------------------
   * Step 1: Configure GPIO Inputs for SW1 (P1.24) and SW2 (P1.25)
   *--------------------------------------------------------------------------*/
  PINSEL2 &= ~(1 << 2); /* Configure P1.16-P1.25 pins as GPIO      */
  IODIR1 &=
      ~((1 << 24) | (1 << 25)); /* Set P1.24 (SW1) & P1.25 (SW2) as inputs */

  /*--------------------------------------------------------------------------
   * Step 2: Initialize On-Chip and External Peripherals
   *--------------------------------------------------------------------------*/
  int_intrrupt(); /* Enable EINT1 (P0.14) via VIC Channel 15  */
  init_rtc();     /* Start internal RTC (32.768 kHz crystal)  */
  UART_init();    /* Initialize UART0 at 9600 baud, 8N1       */
  keypad_int();   /* Configure 4x4 matrix keypad on Port 1    */
  lcd_init();     /* Initialize 16x2 LCD in 8-bit mode        */

  /*--------------------------------------------------------------------------
   * Step 3: Display Startup Banner on 16x2 LCD and UART0 Serial Terminal
   *--------------------------------------------------------------------------*/
  lcd_cmd(0x01);         /* Clear LCD screen                         */
  lcd_cmd(0x80);         /* Move cursor to Line 1, Column 0          */
  lcd_str("SMART_GATE"); /* Display project title on LCD             */

  UART0_TXByte("\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("               SMART GATE                 \r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  delay_s(1); /* Hold welcome banner for ~1 second        */

  lcd_cmd(0x01);          /* Clear LCD screen                         */
  lcd_cmd(0x80);          /* Move cursor to Line 1, Column 0          */
  lcd_str("SYSTEM ON.."); /* Indicate system power-on readiness       */

  UART0_TXByte("SYSTEM ON..\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  delay_s(1); /* Hold status message for ~1 second        */

  /*--------------------------------------------------------------------------
   * Step 4: Boot Password Authentication Loop (pass1 = 2508)
   *--------------------------------------------------------------------------*/
a:
  lcd_cmd(0x01); /* Clear LCD for password prompt            */
  lcd_cmd(0x80); /* Line 1: prompt label                     */
  lcd_str("SYS_ENT_PASS");
  lcd_cmd(0xc0); /* Move cursor to Line 2 for masked digits  */
  delay_ms(2);   /* Brief LCD settle delay                   */

  /* Read up to 4 digits; '*' deletes last digit, '#' submits early */
  while (i1) {
    k1 = find_key(); /* Wait for next debounced keypad key       */

    if (k1 == '*') {        /* Handle backspace key                     */
      if (i1 < 5) {         /* Only erase if at least 1 digit entered   */
        temp1 = temp1 / 10; /* Drop last decimal digit                  */
        i1++;               /* Restore remaining digit allowance        */
        lcd_cmd(0x01);      /* Refresh prompt and remaining '*' masks   */
        lcd_cmd(0x80);
        lcd_str("SYS_ENT_PASS");
        lcd_cmd(0xc0);
        l1 = temp1;
        while (l1) { /* Print one '*' per remaining digit        */
          lcd_data('*');
          l1 /= 10;
        }
      }
      continue; /* Continue reading next key                */
    }

    if (k1 == '#') { /* '#' confirms password entry immediately  */
      break;
    }

    if (k1 >= '0' && k1 <= '9') { /* Accept numeric digits 0-9 only           */
      lcd_data('*');              /* Mask entered digit on LCD                */
      temp1 = (temp1 * 10) + (k1 - '0'); /* Shift and append numeric digit   */
      i1--; /* Decrement remaining key slot count       */
    }
  }

  /* Verify entered password against predefined boot password */
  if (temp1 == pass1) {
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    send_time_date(); /* Log boot unlock timestamp to UART0       */
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("USER MODE\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");

    lcd_cmd(0x01); /* Clear LCD and confirm authentication     */
    lcd_cmd(0x80);
    lcd_str("correct_pass");
    cnt1 = 0; /* Reset wrong-attempt counter on success   */
    delay_s(1);
  } else {
    temp1 = 0;     /* Reset password accumulator               */
    cnt1++;        /* Increment failed attempt counter         */
    lcd_cmd(0x01); /* Show failure count on LCD                */
    lcd_cmd(0x80);
    lcd_str("wrong_pass");
    lcd_data((unsigned char)(cnt1 + 48)); /* Convert count (1-3) to ASCII */
    lcd_str("times");

    /* Enforce 30-second system lockout after 3 consecutive failures */
    if (cnt1 == 3) {
      p = 30; /* Initialize 30-second countdown           */
      UART0_TXByte("\r\n------------------------------------------\r\n");
      UART0_TXByte("SYSTEM LOCK 30s\r\n");
      UART0_TXByte("------------------------------------------\r\n");

      while (p) { /* Tick down 1 second at a time on LCD      */
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("SYSTEM LOCK ");
        lcd_int_num(p); /* Display remaining lockout seconds        */
        lcd_str("s.");
        delay_s(1);
        p--;
      }
    }

    delay_s(1); /* Pause before prompting again             */
    i1 = 5;     /* Reset keypad character limit             */
    goto a;     /* Re-prompt for boot password              */
  }

  /*--------------------------------------------------------------------------
   * Step 5: Main User Mode Loop (Idle RTC Clock + SW1/SW2 Switch Polling)
   *--------------------------------------------------------------------------*/
  while (1) {
    lcd_cmd(0x01); /* Clear LCD before refreshing clock        */
    print();       /* Display live RTC time, weekday, and date */

    /* Poll SW1 (P1.24, active-low) -> Visitor Entry Mode */
    if ((IOPIN1 & (1 << 24)) == 0) {
      delay_ms(10); /* 10 ms switch debounce delay              */
      if ((IOPIN1 & (1 << 24)) == 0) {
        lcd_cmd(0x01); /* Clear LCD and enter Entry Mode           */
        lcd_cmd(0x80);
        entry_mode(); /* Process visitor check-in                 */
        while ((IOPIN1 & (1 << 24)) == 0)
          ; /* Wait until SW1 is released               */
      }
    }

    /* Poll SW2 (P1.25, active-low) -> Visitor Exit Mode */
    if ((IOPIN1 & (1 << 25)) == 0) {
      delay_ms(10); /* 10 ms switch debounce delay              */
      if ((IOPIN1 & (1 << 25)) == 0) {
        lcd_cmd(0x01); /* Clear LCD and enter Exit Mode            */
        lcd_cmd(0x80);
        exit_mode(); /* Process visitor check-out & duration     */
        while ((IOPIN1 & (1 << 25)) == 0)
          ; /* Wait until SW2 is released               */
      }
    }
  }
}
