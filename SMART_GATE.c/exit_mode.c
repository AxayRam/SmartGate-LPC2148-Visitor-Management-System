/**
 * @file    exit_mode.c
 * @brief   Visitor Exit Mode, stay duration calculation, and record cleanup.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/**
 * @brief Handles Visitor Exit Mode triggered by SW2 (P1.25).
 */
void exit_mode(void) { /* Begin Visitor Exit Mode function             */
  char str[7];         /* Buffer for 6-character exiting ID + '\0'     */
  char key2;           /* Character returned by keypad scan            */
  int i;               /* Loop index for keypad input & record search  */
  int found = -1;      /* Index of matching record in old[], or -1     */
  int h;               /* Loop index to redraw ID after '*' backspace  */
  int j;               /* Local copy of active occupancy count l       */
  int hh, mm, ss;      /* Stay duration hours, minutes, and seconds    */
  long t_in;           /* Entry time converted to seconds since 00:00  */
  long t_out;          /* Exit time converted to seconds since 00:00   */
  long d;              /* Elapsed stay duration in seconds             */

  j = l;           /* Snapshot current inside visitor count        */
  if (j == 0) {    /* Reject exit if gate is currently empty       */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("NO MEMBER INSIDE"); /* Display empty gate notice on LCD */

    UART0_TXByte(
        "\r\n------------------------------------------\r\n"); /* Divider */
    UART0_TXByte(
        "NO ENTRY AVAILABLE\r\n"); /* Log empty exit attempt over UART0 */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Divider */
    delay_s(1); /* Hold message for ~1 second                   */
    return;     /* Exit function immediately                    */
  } /* End empty-gate check                         */

  lcd_cmd(0x01);             /* Clear LCD display                            */
  lcd_cmd(0x80);             /* Move cursor to Line 1, Column 0              */
  lcd_str("EXIT_ID:A00BC0"); /* Display exit ID prompt on Line 1             */
  lcd_cmd(0xc0);             /* Move cursor to Line 2 for ID input           */

  i = 0;               /* Initialize character counter to 0            */
  while (i < 6) {      /* Read 6 characters from keypad                */
    key2 = find_key(); /* Wait for debounced keypad key                */

    if (key2 == '*') { /* Check if backspace ('*') key was pressed     */
      if (i > 0) {     /* Only erase if at least 1 char was entered    */
        i--;           /* Decrement character count                    */
        str[i] = '\0'; /* Remove last character from buffer            */
        lcd_cmd(0x01); /* Clear LCD to redraw prompt & remaining chars */
        lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
        lcd_str("EXIT_ID:A00BC0"); /* Redraw exit ID prompt */
        lcd_cmd(0xc0);  /* Move cursor to Line 2, Column 0              */
        h = 0;          /* Reset redraw index                           */
        while (h < i) { /* Loop over kept characters                    */
          lcd_data(
              (unsigned char)str[h]); /* Print kept character on LCD Line 2 */
          h++; /* Advance redraw index                         */
        } /* End redraw loop                              */
      } /* End non-empty backspace check                */
      continue; /* Skip storing '*' and read next key           */
    } /* End '*' backspace check                      */

    str[i] = key2; /* Store key character in ID buffer             */
    lcd_data((unsigned char)str[i]); /* Echo character on LCD Line 2 */
    i++; /* Advance character index                      */
  } /* End 6-character exit ID input loop           */
  str[6] = '\0'; /* Null-terminate the 6-character ID string     */

  for (i = 0; i < l; i++) { /* Search active inside records old[0..l-1]     */
    if (strcmp(old[i].ID, str) ==
        0) {     /* Check if active record ID matches entered ID */
      found = i; /* Record matched index in found                */
      break;     /* Stop searching active records                */
    } /* End ID comparison                            */
  } /* End active record search loop                */

  if (found >= 0) { /* Case 1: Exiting visitor found inside         */
    t_in = old[found].ohour * 3600L + old[found].omin * 60L +
           old[found].osec; /* Entry s */
    t_out = HOUR * 3600L + MIN * 60L +
            SEC;      /* Exit time in seconds since midnight        */
    d = t_out - t_in; /* Compute elapsed seconds                      */
    if (d < 0) {      /* Check if exit happened after midnight        */
      d += 86400L;    /* Add 24 hours (86,400 s) for midnight rollover*/
    } /* End midnight rollover check                  */
    hh = (int)(d / 3600L); /* Convert elapsed seconds to whole hours       */
    mm = (int)((d % 3600L) / 60L); /* Extract remaining whole minutes */
    ss = (int)(d % 60L); /* Extract remaining seconds                    */

    lcd_cmd(0x01);           /* Clear LCD display                            */
    lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
    lcd_str("SUCCESS..");    /* Display exit success header                  */
    lcd_cmd(0xC0);           /* Move cursor to Line 2, Column 0              */
    lcd_str("EXIT_CONFIRM"); /* Display exit confirmation message            */

    UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
    UART0_TXByte("EXIT DONE= "); /* Send exit confirmation label */
    UART0_TXByte(old[found].ID); /* Send exiting Visitor ID */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("ID:"); /* Send "ID:" label                             */
    UART0_TXByte(old[found].ID); /* Send Visitor ID */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    send_time_date();     /* Send current RTC TIME/DATE/DAY over UART0    */
    UART0_TXByte("DURATION:"); /* Send stay duration label */
    UART0_Char(
        (char)((hh / 10) + 48)); /* Send duration hours tens digit in ASCII */
    UART0_Char(
        (char)((hh % 10) + 48)); /* Send duration hours units digit in ASCII */
    UART0_Char(':'); /* Send colon separator                         */
    UART0_Char(
        (char)((mm / 10) + 48)); /* Send duration minutes tens digit in ASCII */
    UART0_Char((char)((mm % 10) +
                      48)); /* Send duration minutes units digit in ASCII   */
    UART0_Char(':');        /* Send colon separator                         */
    UART0_Char(
        (char)((ss / 10) + 48)); /* Send duration seconds tens digit in ASCII */
    UART0_Char((char)((ss % 10) +
                      48)); /* Send duration seconds units digit in ASCII   */
    UART0_TXByte("\r\n");   /* End DURATION line with CR+LF                 */

    memmove(&old[found],
            &old[found + 1], /* Shift remaining active records left by 1     */
            (size_t)(l - found - 1) *
                sizeof(old1)); /* Byte size of trailing records     */
    l--; /* Decrement active occupancy count             */

    UART0_TXByte("INSIDE="); /* Send updated occupancy label                 */
    UART0_Char((char)((l / 10) + 48)); /* Send occupancy tens digit in ASCII */
    UART0_Char((char)((l % 10) + 48)); /* Send occupancy units digit in ASCII */
    UART0_TXByte("\r\n"); /* End INSIDE line with CR+LF                   */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Print
                                                                  divider*/
  } else {         /* Case 2: Entered ID is not currently inside   */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("NO_ENTRY_AVAIL "); /* Display invalid exit error on LCD */

    UART0_TXByte(
        "\r\n------------------------------------------\r\n"); /* Divider */
    UART0_TXByte("NO ENTRY FOUND: "); /* Log unknown exit label */
    UART0_TXByte(str);    /* Log entered Visitor ID                       */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Divider */
    delay_s(1); /* Hold error message for ~1 second             */
  } /* End exit outcome branch                      */

  delay_s(1); /* Hold final status briefly before returning   */
} /* End of exit_mode()                           */
