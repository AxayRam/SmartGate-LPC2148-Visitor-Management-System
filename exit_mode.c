/**
 *     exit_mode.c
 *    Visitor Exit Mode, stay duration calculation, and record cleanup.
 *
 * Verifies that at least one visitor is inside, reads the exiting 6-character
 * ID, computes stay duration in HH:MM:SS (with midnight rollover handling),
 * removes the record from RAM, and transmits the exit audit log over UART0.
 */

#include "smart_gate.h"

/**
 *   Processes a visitor exit when SW2 (P1.25) is pressed.
 *         Checks occupancy, reads 6-char ID, searches old[0..l-1], computes
 *         stay duration, shifts remaining records, and logs to LCD & UART0.
 */
void exit_mode(void) {
  char str[7];    /* Buffer for 6-character exiting ID + null terminator    */
  char key2;      /* Current key returned by keypad scan                    */
  int i;          /* Loop index for keypad input and active record search   */
  int found = -1; /* Index of matched visitor in old[], or -1 if not found  */
  int h;          /* Loop index for redrawing ID characters after '*'       */
  int j;          /* Snapshot of active visitor count l                     */
  int hh, mm, ss; /* Calculated stay duration components (Hours, Min, Sec)  */
  long t_in;      /* Entry time converted to seconds since midnight         */
  long t_out;     /* Exit time converted to seconds since midnight          */
  long d;         /* Elapsed stay duration in seconds                       */

  /* Step 1: Reject exit if no visitors are currently inside */
  j = l;
  if (j == 0) {
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("NO MEMBER INSIDE");

    UART0_TXByte("\r\n------------------------------------------\r\n");
    UART0_TXByte("NO ENTRY AVAILABLE\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
    delay_s(1);
    return;
  }

  /* Step 2: Prompt user to enter exiting 6-character Visitor ID */
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("EXIT_ID:A00BC0");
  lcd_cmd(0xc0);

  /* Read 6 characters from keypad; '*' deletes the last entered character */
  i = 0;
  while (i < 6) {
    key2 = find_key(); /* Wait for debounced keypad input          */

    if (key2 == '*') { /* Backspace handling                       */
      if (i > 0) {
        i--;
        str[i] = '\0';
        lcd_cmd(0x01); /* Redraw exit prompt and remaining chars   */
        lcd_cmd(0x80);
        lcd_str("EXIT_ID:A00BC0");
        lcd_cmd(0xc0);
        h = 0;
        while (h < i) {
          lcd_data((unsigned char)str[h]);
          h++;
        }
      }
      continue;
    }

    str[i] = key2; /* Append character to ID buffer            */
    lcd_data((unsigned char)str[i]); /* Echo character on LCD Line 2 */
    i++;
  }
  str[6] = '\0'; /* Null-terminate ID string                 */

  /* Step 3: Search active RAM records for the entered Visitor ID */
  for (i = 0; i < l; i++) {
    if (strcmp(old[i].ID, str) == 0) {
      found = i; /* Record found at index i                  */
      break;
    }
  }

  /* Step 4: Calculate duration & remove record, or report invalid exit */
  if (found >= 0) {
    /* Convert entry and exit times to seconds since midnight */
    t_in = old[found].ohour * 3600L + old[found].omin * 60L + old[found].osec;
    t_out = HOUR * 3600L + MIN * 60L + SEC;
    d = t_out - t_in;
    if (d < 0) { /* Handle midnight rollover (+24 hours)     */
      d += 86400L;
    }
    hh = (int)(d / 3600L); /* Total whole hours stayed                 */
    mm = (int)((d % 3600L) / 60L); /* Remaining whole minutes */
    ss = (int)(d % 60L); /* Remaining seconds                        */

    /* Display exit confirmation on 16x2 LCD */
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("SUCCESS..");
    lcd_cmd(0xC0);
    lcd_str("EXIT_CONFIRM");

    /* Transmit timestamped exit and stay duration log over UART0 */
    UART0_TXByte("\r\n");
    UART0_TXByte("EXIT DONE= ");
    UART0_TXByte(old[found].ID);
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("ID:");
    UART0_TXByte(old[found].ID);
    UART0_TXByte("\r\n");
    send_time_date();
    UART0_TXByte("DURATION:");
    UART0_Char((char)((hh / 10) + 48)); /* Duration hours tens digit */
    UART0_Char((char)((hh % 10) + 48)); /* Duration hours units digit */
    UART0_Char(':');
    UART0_Char((char)((mm / 10) + 48)); /* Duration minutes tens digit */
    UART0_Char((char)((mm % 10) + 48)); /* Duration minutes units digit */
    UART0_Char(':');
    UART0_Char((char)((ss / 10) + 48)); /* Duration seconds tens digit */
    UART0_Char((char)((ss % 10) + 48)); /* Duration seconds units digit */
    UART0_TXByte("\r\n");

    /* Compact active visitor array by shifting subsequent records left */
    memmove(&old[found], &old[found + 1],
            (size_t)(l - found - 1) * sizeof(old1));
    l--; /* Decrement active occupancy counter       */

    /* Log updated occupancy count */
    UART0_TXByte("INSIDE=");
    UART0_Char((char)((l / 10) + 48));
    UART0_Char((char)((l % 10) + 48));
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
  } else {
    /* Reject exit when ID is not currently inside the gate */
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("NO_ENTRY_AVAIL ");

    UART0_TXByte("\r\n------------------------------------------\r\n");
    UART0_TXByte("NO ENTRY FOUND: ");
    UART0_TXByte(str);
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
    delay_s(1);
  }

  delay_s(1); /* Brief display hold before returning      */
}
