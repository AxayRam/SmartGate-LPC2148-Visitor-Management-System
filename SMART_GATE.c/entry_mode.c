/**
 * @file    entry_mode.c
 * @brief   Visitor Entry Mode and RTC-to-UART0 timestamp formatting.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/* Predefined list of 10 authorized 6-character Visitor IDs stored in Flash */
char ID_ARRAY[][7] = {
    "A26BC0", "A26BC1", "A26BC2", "A26BC3", "A26BC4",  /* Authorized IDs 0-4  */
    "A26BC5", "A26BC6", "A26BC7", "A26BC8", "A26BC9"}; /* Authorized IDs 5-9 */
#define ID_COUNT                                                               \
  (sizeof(ID_ARRAY) / sizeof(ID_ARRAY[0])) /* Number of authorized IDs */

int l = 0;    /* Current occupancy count of inside visitors   */
old1 old[10]; /* RAM array storing up to 10 inside visitors   */

/**
 * @brief Transmits current RTC TIME, DATE, and DAY over UART0.
 */
void send_time_date(void) { /* Begin RTC-to-UART0 timestamp print function  */
  UART0_TXByte("TIME:");    /* Send "TIME:" label over UART0                */
  UART0_Char((char)((HOUR / 10) + 48)); /* Send hour tens digit in ASCII */
  UART0_Char((char)((HOUR % 10) + 48)); /* Send hour units digit in ASCII */
  UART0_Char(':'); /* Send colon separator                         */
  UART0_Char((char)((MIN / 10) + 48)); /* Send minute tens digit in ASCII */
  UART0_Char((char)((MIN % 10) + 48)); /* Send minute units digit in ASCII */
  UART0_Char(':'); /* Send colon separator                         */
  UART0_Char((char)((SEC / 10) + 48)); /* Send second tens digit in ASCII */
  UART0_Char((char)((SEC % 10) + 48)); /* Send second units digit in ASCII */
  UART0_TXByte("\r\n"); /* End TIME line with CR+LF                     */

  UART0_TXByte("DATE:"); /* Send "DATE:" label over UART0                */
  UART0_Char(
      (char)((DOM / 10) + 48)); /* Send day-of-month tens digit in ASCII */
  UART0_Char(
      (char)((DOM % 10) + 48)); /* Send day-of-month units digit in ASCII */
  UART0_Char('/'); /* Send slash separator                         */
  UART0_Char((char)((MONTH / 10) + 48)); /* Send month tens digit in ASCII */
  UART0_Char((char)((MONTH % 10) + 48)); /* Send month units digit in ASCII */
  UART0_Char('/'); /* Send slash separator                         */
  UART0_Char(
      (char)((YEAR / 1000) + 48)); /* Send year thousands digit in ASCII     */
  UART0_Char(
      (char)(((YEAR / 100) % 10) + 48)); /* Send year hundreds digit in ASCII */
  UART0_Char(
      (char)(((YEAR / 10) % 10) + 48)); /* Send year tens digit in ASCII */
  UART0_Char((char)((YEAR % 10) + 48)); /* Send year units digit in ASCII */
  UART0_TXByte("\r\n"); /* End DATE line with CR+LF                     */

  UART0_TXByte("DAY:");  /* Send "DAY:" label over UART0                 */
  switch (DOW) {         /* Select 3-letter weekday from RTC DOW (0-6)   */
  case 0:                /* Case 0: Sunday                               */
    UART0_TXByte("SUN"); /* Transmit "SUN"                               */
    break;               /* Exit switch                                  */
  case 1:                /* Case 1: Monday                               */
    UART0_TXByte("MON"); /* Transmit "MON"                               */
    break;               /* Exit switch                                  */
  case 2:                /* Case 2: Tuesday                              */
    UART0_TXByte("TUE"); /* Transmit "TUE"                               */
    break;               /* Exit switch                                  */
  case 3:                /* Case 3: Wednesday                            */
    UART0_TXByte("WED"); /* Transmit "WED"                               */
    break;               /* Exit switch                                  */
  case 4:                /* Case 4: Thursday                             */
    UART0_TXByte("THU"); /* Transmit "THU"                               */
    break;               /* Exit switch                                  */
  case 5:                /* Case 5: Friday                               */
    UART0_TXByte("FRI"); /* Transmit "FRI"                               */
    break;               /* Exit switch                                  */
  case 6:                /* Case 6: Saturday                             */
    UART0_TXByte("SAT"); /* Transmit "SAT"                               */
    break;               /* Exit switch                                  */
  } /* End weekday switch                           */
  UART0_TXByte("\r\n"); /* End DAY line with CR+LF                      */
} /* End of send_time_date()                      */

/**
 * @brief Handles Visitor Entry Mode triggered by SW1 (P1.24).
 */
void entry_mode(void) {   /* Begin Visitor Entry Mode function            */
  char str[7];            /* Buffer to store 6-char ID + '\0' terminator  */
  char key1;              /* Character returned by keypad scan            */
  int h;                  /* Loop index to redraw characters on backspace */
  int j;                  /* Loop index to scan active visitors in old[]  */
  int i;                  /* Loop index for input & ID_ARRAY search       */
  int found = -1;         /* Index in ID_ARRAY if valid & outside; else-1 */
  int already_inside = 0; /* Flag = 1 if visitor ID is already checked in */

  if (l >= 10) {          /* Check if occupancy has reached max (10)      */
    lcd_cmd(0x01);        /* Clear LCD display                            */
    lcd_cmd(0x80);        /* Move cursor to Line 1, Column 0              */
    lcd_str("GATE FULL"); /* Display gate full notice on LCD              */
    UART0_TXByte(
        "\r\n------------------------------------------\r\n"); /* Divider */
    UART0_TXByte("GATE FULL\r\n"); /* Log gate full condition to UART0 */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Divider     */
    delay_s(1); /* Hold message for ~1 second                   */
    return;     /* Abort entry and return to main loop          */
  } /* End capacity check                           */

  lcd_cmd(0x01);              /* Clear LCD display                            */
  lcd_cmd(0x80);              /* Move cursor to Line 1, Column 0              */
  lcd_str("Enter_ID:A00BC0"); /* Show ID format prompt on Line 1              */
  lcd_cmd(0xc0);              /* Move cursor to Line 2 for ID input           */

  i = 0;               /* Initialize entered character count to 0      */
  while (i < 6) {      /* Read exactly 6 characters for Visitor ID     */
    key1 = find_key(); /* Wait for debounced keypad key                */

    if (key1 == '*') { /* Check if backspace ('*') key was pressed     */
      if (i > 0) {     /* Only erase if at least 1 char was entered    */
        i--;           /* Step character index back by 1               */
        str[i] = '\0'; /* Clear removed character in buffer            */
        lcd_cmd(0x01); /* Clear LCD to redraw prompt & remaining chars */
        lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
        lcd_str("Enter_ID:A00BC0"); /* Redraw ID format prompt */
        lcd_cmd(0xc0);  /* Move cursor to Line 2, Column 0              */
        h = 0;          /* Reset redraw index                           */
        while (h < i) { /* Loop over remaining characters               */
          lcd_data((
              unsigned char)str[h]); /* Re-print kept character on LCD Line 2 */
          h++; /* Advance redraw index                         */
        } /* End redraw loop                              */
      } /* End non-empty backspace check                */
      continue; /* Skip storing '*' and read next key           */
    } /* End '*' backspace check                      */

    str[i] = key1; /* Store pressed key in ID buffer               */
    lcd_data((unsigned char)str[i]); /* Echo entered character on LCD Line 2 */
    i++; /* Advance character index                      */
  } /* End 6-character ID input loop                */
  str[6] = '\0'; /* Null-terminate the 6-character ID string     */

  for (i = 0; i < (int)ID_COUNT;
       i++) { /* Search all 10 authorized IDs in Flash        */
    if (strcmp(ID_ARRAY[i], str) ==
        0) { /* Check if entered ID matches ID_ARRAY[i]      */
      for (j = 0; j < l; j++) { /* Search active inside visitor records */
        if (strcmp(old[j].ID, str) ==
            0) {              /* Check if ID is already present in old[]     */
          already_inside = 1; /* Mark duplicate entry flag                    */
          break;              /* Stop scanning old[]                          */
        } /* End duplicate match check                    */
      } /* End active visitor scan loop                 */
      if (!already_inside) { /* If ID is authorized and not already inside   */
        found = i;           /* Save authorized index in found               */
      } /* End not-inside check                         */
      break; /* Stop searching ID_ARRAY                      */
    } /* End ID_ARRAY match check                     */
  } /* End authorized ID search loop                */

  if (found >= 0) { /* Case 1: Authorized ID and not inside         */
    strcpy(old[l].ID,
           ID_ARRAY[found]); /* Copy Visitor ID into active RAM slot l       */
    old[l].odate = DOM;      /* Save entry day of month from RTC DOM         */
    old[l].omonth = MONTH;   /* Save entry month from RTC MONTH              */
    old[l].oyear = YEAR;     /* Save entry year from RTC YEAR                */
    old[l].osec = SEC;       /* Save entry second from RTC SEC               */
    old[l].omin = MIN;       /* Save entry minute from RTC MIN               */
    old[l].ohour = HOUR;     /* Save entry hour from RTC HOUR                */
    l++;                     /* Increment active inside visitor count        */

    lcd_cmd(0x01);            /* Clear LCD display                            */
    lcd_cmd(0x80);            /* Move cursor to Line 1, Column 0              */
    lcd_str("SUCCESS..");     /* Display entry success header                 */
    lcd_cmd(0xC0);            /* Move cursor to Line 2, Column 0              */
    lcd_str("ENTRY_CONFIRM"); /* Display entry confirmation message           */

    UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
    UART0_TXByte("ENTRY_CONFIRM="); /* Send entry confirm prefix */
    UART0_TXByte(ID_ARRAY[found]);  /* Send entered Visitor ID  */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("ID:"); /* Send "ID:" label                             */
    UART0_TXByte(ID_ARRAY[found]); /* Send Visitor ID */
    UART0_TXByte("\r\n");    /* End line with CR+LF                          */
    send_time_date();        /* Send current RTC TIME/DATE/DAY over UART0    */
    UART0_TXByte("INSIDE="); /* Send occupancy label                         */
    UART0_Char((char)((l / 10) + 48)); /* Send occupancy tens digit in ASCII */
    UART0_Char((char)((l % 10) + 48)); /* Send occupancy units digit in ASCII */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Print
                                                                  divider*/
  } else if (already_inside) { /* Case 2: Authorized ID is already inside */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("ALREADY INSIDE"); /* Display duplicate entry warning on LCD */

    UART0_TXByte(
        "\r\n------------------------------------------\r\n"); /* Divider */
    UART0_TXByte("ALREADY INSIDE: "); /* Log duplicate attempt label */
    UART0_TXByte(str);    /* Log duplicate Visitor ID                     */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Divider */
    delay_s(1);           /* Hold duplicate warning for ~1 second         */
  } else {                /* Case 3: Entered ID is not in ID_ARRAY        */
    UART0_TXByte("\r\n"); /* Send leading newline                         */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("ID:"); /* Send "ID:" label                             */
    UART0_TXByte(str);   /* Send unauthorized ID string                  */
    UART0_TXByte(" NOT FOUND, FAILED\r\n"); /* Log rejection reason */
    send_time_date(); /* Log timestamp of unauthorized attempt        */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte(str);    /* Echo invalid ID                              */
    UART0_TXByte("\r\n"); /* End line with CR+LF                          */
    UART0_TXByte("INVALID ID\r\n"); /* Log invalid ID marker */
    UART0_TXByte(
        "------------------------------------------\r\n\r\n"); /* Print
                                                                  divider*/

    lcd_cmd(0x01);         /* Clear LCD display                            */
    lcd_cmd(0x80);         /* Move cursor to Line 1, Column 0              */
    lcd_str("INVALID ID"); /* Display invalid ID error on LCD              */
    delay_s(1);            /* Hold error message for ~1 second             */
  } /* End entry outcome branch                     */

  delay_s(1); /* Hold final status briefly before returning   */
} /* End of entry_mode()                          */
