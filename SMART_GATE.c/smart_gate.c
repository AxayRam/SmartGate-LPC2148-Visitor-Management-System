/**
 * @file    smart_gate.c
 * @brief   Main entry point for the SmartGate LPC2148 Visitor Management
 * System.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

int pass1 = 2508; /* Predefined 4-digit system startup password   */

/**
 * @brief Application entry point: boots SmartGate, verifies startup password,
 *        displays live RTC on LCD, and polls SW1 (Entry) & SW2 (Exit).
 */
int main(void) { /* Begin main application function              */
  int temp1 = 0; /* Accumulator for entered startup password     */
  int l1;        /* Temp copy of temp1 to redraw '*' on backspace*/
  int p;         /* Countdown seconds for 30-second lockout      */
  int i1 = 5;    /* Max keypad inputs (4 digits + '#' key)       */
  char k1;       /* Character returned from keypad scan          */
  int cnt1 = 0;  /* Counter for consecutive wrong boot attempts  */

  PINSEL2 &= ~(1 << 2); /* Select GPIO function for Port 1 upper pins   */
  IODIR1 &= ~((1 << 24) |
              (1 << 25)); /* Set P1.24 (SW1) & P1.25 (SW2) as inputs (0)  */

  int_intrrupt(); /* Initialize EINT1 (P0.14) and VIC Channel 15  */
  init_rtc();     /* Initialize internal RTC (32.768 kHz crystal) */
  UART_init();    /* Initialize UART0 at 9600 baud, 8N1           */
  keypad_int();   /* Initialize 4x4 matrix keypad on P1.16-P1.23  */
  lcd_init();     /* Initialize 16x2 LCD in 8-bit mode            */

  lcd_cmd(0x01);         /* Clear LCD display                            */
  lcd_cmd(0x80);         /* Set LCD cursor to Line 1, Column 0           */
  lcd_str("SMART_GATE"); /* Print system title banner on LCD             */

  UART0_TXByte("\r\n"); /* Send blank newline to serial terminal        */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print top border  */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print second line */
  UART0_TXByte(
      "               SMART GATE                 \r\n"); /* Print UART title  */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print divider     */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print bottom line */
  delay_s(1); /* Wait ~1 second so banner stays readable      */

  lcd_cmd(0x01);          /* Clear LCD display                            */
  lcd_cmd(0x80);          /* Set LCD cursor to Line 1, Column 0           */
  lcd_str("SYSTEM ON.."); /* Print system power-on message on LCD         */

  UART0_TXByte("SYSTEM ON..\r\n"); /* Log system power-on status to UART0 */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print divider     */
  delay_s(1); /* Wait ~1 second before password prompt        */

a:                         /* Label to re-prompt for boot password         */
  lcd_cmd(0x01);           /* Clear LCD before showing password prompt     */
  lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
  lcd_str("SYS_ENT_PASS"); /* Prompt operator to enter system password     */
  lcd_cmd(0xc0);           /* Move cursor to Line 2, Column 0              */
  delay_ms(2);             /* Short 2 ms delay for LCD cursor settle       */

  while (i1) {       /* Loop while remaining digit slots > 0         */
    k1 = find_key(); /* Wait for next debounced key from keypad      */

    if (k1 == '*') {        /* Check if backspace ('*') key was pressed     */
      if (i1 < 5) {         /* Only delete if at least 1 digit was entered  */
        temp1 = temp1 / 10; /* Remove last decimal digit from accumulator   */
        i1++;               /* Restore one available digit slot             */
        lcd_cmd(0x01);      /* Clear LCD to redraw prompt & remaining '*'   */
        lcd_cmd(0x80);      /* Move cursor to Line 1, Column 0              */
        lcd_str("SYS_ENT_PASS"); /* Re-display password prompt */
        lcd_cmd(0xc0);   /* Move cursor to Line 2, Column 0              */
        l1 = temp1;      /* Copy remaining digits to temp variable l1    */
        while (l1) {     /* Loop once per remaining entered digit        */
          lcd_data('*'); /* Print masked '*' character for each digit    */
          l1 /= 10;      /* Shift decimal digits right by one place      */
        } /* End '*' mask redraw loop                     */
      } /* End non-empty backspace check                */
      continue; /* Skip rest of loop and read next key          */
    } /* End '*' backspace check                      */

    if (k1 == '#') { /* Check if confirm ('#') key was pressed       */
      break;         /* Exit keypad input loop to verify password    */
    } /* End '#' confirm check                        */

    if (k1 >= '0' && k1 <= '9') { /* Accept numeric keypad characters '0'-'9' */
      lcd_data('*'); /* Display masked '*' on LCD for security       */
      temp1 = (temp1 * 10) +
              (k1 - '0'); /* Append numeric digit to temp1 accumulator    */
      i1--;               /* Decrement remaining input slot counter       */
    } /* End numeric digit check                      */
  } /* End boot password input loop                 */

  if (temp1 == pass1) {   /* Compare entered password with pass1 (2508)   */
    UART0_TXByte("\r\n"); /* Send newline before unlock log               */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    send_time_date(); /* Send current RTC TIME/DATE/DAY over UART0    */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("USER MODE\r\n"); /* Log entry into normal User Mode */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Print
                                                                  divider*/

    lcd_cmd(0x01);           /* Clear LCD display                            */
    lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
    lcd_str("correct_pass"); /* Display password accepted confirmation       */
    cnt1 = 0;                /* Reset wrong-attempt counter to zero          */
    delay_s(1);              /* Hold confirmation message for ~1 second      */
  } else {                   /* Else entered password does not match pass1   */
    temp1 = 0;               /* Reset password accumulator for next try      */
    cnt1++;                  /* Increment consecutive failed attempt count   */
    lcd_cmd(0x01);           /* Clear LCD display                            */
    lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
    lcd_str("wrong_pass");   /* Display wrong password prefix                */
    lcd_data(
        (unsigned char)(cnt1 +
                        48)); /* Display failure number ('1', '2', or '3')    */
    lcd_str("times");         /* Complete wrong password count message        */

    if (cnt1 == 3) { /* Check if 3 consecutive failures occurred     */
      p = 30;        /* Initialize 30-second lockout timer           */
      UART0_TXByte(
          "\r\n------------------------------------------\r\n"); /* Divider */
      UART0_TXByte(
          "SYSTEM LOCK 30s\r\n"); /* Log 30-second lockout event to UART0 */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */

      while (p) {      /* Count down from 30 seconds to 1              */
        lcd_cmd(0x01); /* Clear LCD for countdown refresh              */
        lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
        lcd_str("SYSTEM LOCK "); /* Display lock prefix */
        lcd_int_num(p); /* Display remaining seconds integer            */
        lcd_str("s.");  /* Append seconds unit suffix                   */
        delay_s(1);     /* Wait ~1 second per countdown step            */
        p--;            /* Decrement remaining lockout seconds          */
      } /* End 30-second lockout loop                   */
    } /* End 3-failure lockout check                  */

    delay_s(1); /* Pause ~1 second before retry                 */
    i1 = 5;     /* Reset keypad input slot allowance            */
    goto a;     /* Jump back to label 'a' to re-prompt password */
  } /* End boot password verification block         */

  while (1) {      /* Infinite main loop in User Mode              */
    lcd_cmd(0x01); /* Clear LCD before updating live clock         */
    print();       /* Display current RTC time, weekday, and date  */

    if ((IOPIN1 & (1 << 24)) ==
        0) {        /* Check if SW1 (P1.24) is pressed (active-low) */
      delay_ms(10); /* Wait 10 ms to debounce mechanical switch     */
      if ((IOPIN1 & (1 << 24)) == 0) { /* Re-verify SW1 is still pressed */
        lcd_cmd(0x01); /* Clear LCD before entering Entry Mode         */
        lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
        entry_mode();  /* Execute Visitor Entry Mode workflow          */
        while ((IOPIN1 & (1 << 24)) == 0) /* Wait while SW1 remains held down */
          ; /* Empty wait loop until SW1 is released        */
      } /* End debounced SW1 check                      */
    } /* End SW1 polling check                        */

    if ((IOPIN1 & (1 << 25)) ==
        0) {        /* Check if SW2 (P1.25) is pressed (active-low) */
      delay_ms(10); /* Wait 10 ms to debounce mechanical switch     */
      if ((IOPIN1 & (1 << 25)) == 0) { /* Re-verify SW2 is still pressed */
        lcd_cmd(0x01); /* Clear LCD before entering Exit Mode          */
        lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
        exit_mode();   /* Execute Visitor Exit Mode workflow           */
        while ((IOPIN1 & (1 << 25)) == 0) /* Wait while SW2 remains held down */
          ; /* Empty wait loop until SW2 is released        */
      } /* End debounced SW2 check                      */
    } /* End SW2 polling check                        */
  } /* Repeat main User Mode loop forever           */
} /* End of main()                                */
