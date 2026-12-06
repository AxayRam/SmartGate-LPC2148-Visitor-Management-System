/**
 *    entry_mode.c
 *   Visitor Entry Mode and RTC-to-UART0 timestamp formatting.
 *
 * Maintains the authorized Visitor ID database (A26BC0 - A26BC9) in Flash
 * memory, tracks currently inside visitors in RAM (old[10]), prevents
 * duplicate check-ins and over-capacity entries, and logs events via UART0.
 */

#include "smart_gate.h"

/* Predefined list of 10 authorized 6-character Visitor IDs stored in Flash */
char ID_ARRAY[][7] = {"A26BC0", "A26BC1", "A26BC2", "A26BC3", "A26BC4",
                      "A26BC5", "A26BC6", "A26BC7", "A26BC8", "A26BC9"};

/* Total number of authorized IDs calculated at compile time */
#define ID_COUNT (sizeof(ID_ARRAY) / sizeof(ID_ARRAY[0]))

int l = 0;    /* Active occupancy counter: number of visitors inside (0-10) */
old1 old[10]; /* RAM table holding entry timestamps & IDs of inside visitors */

/**
 *   Formats and transmits the current RTC time, date, and day over UART0.
 *         Output format:
 *         TIME:HH:MM:SS
 *         DATE:DD/MM/YYYY
 *         DAY:SUN..SAT
 */
void send_time_date(void) {
  /* Transmit TIME:HH:MM:SS using ASCII digit conversion (+ 48 = +'0') */
  UART0_TXByte("TIME:");
  UART0_Char((char)((HOUR / 10) + 48)); /* Hour tens digit                  */
  UART0_Char((char)((HOUR % 10) + 48)); /* Hour units digit                 */
  UART0_Char(':');
  UART0_Char((char)((MIN / 10) + 48)); /* Minute tens digit                */
  UART0_Char((char)((MIN % 10) + 48)); /* Minute units digit               */
  UART0_Char(':');
  UART0_Char((char)((SEC / 10) + 48)); /* Second tens digit                */
  UART0_Char((char)((SEC % 10) + 48)); /* Second units digit               */
  UART0_TXByte("\r\n");

  /* Transmit DATE:DD/MM/YYYY */
  UART0_TXByte("DATE:");
  UART0_Char((char)((DOM / 10) + 48)); /* Day-of-month tens digit          */
  UART0_Char((char)((DOM % 10) + 48)); /* Day-of-month units digit         */
  UART0_Char('/');
  UART0_Char((char)((MONTH / 10) + 48)); /* Month tens digit                 */
  UART0_Char((char)((MONTH % 10) + 48)); /* Month units digit                */
  UART0_Char('/');
  UART0_Char((char)((YEAR / 1000) + 48));       /* Year thousands digit      */
  UART0_Char((char)(((YEAR / 100) % 10) + 48)); /* Year hundreds digit       */
  UART0_Char((char)(((YEAR / 10) % 10) + 48));  /* Year tens digit           */
  UART0_Char((char)((YEAR % 10) + 48));         /* Year units digit          */
  UART0_TXByte("\r\n");

  /* Transmit 3-letter weekday abbreviation mapped from RTC DOW (0-6) */
  UART0_TXByte("DAY:");
  switch (DOW) {
  case 0:
    UART0_TXByte("SUN");
    break;
  case 1:
    UART0_TXByte("MON");
    break;
  case 2:
    UART0_TXByte("TUE");
    break;
  case 3:
    UART0_TXByte("WED");
    break;
  case 4:
    UART0_TXByte("THU");
    break;
  case 5:
    UART0_TXByte("FRI");
    break;
  case 6:
    UART0_TXByte("SAT");
    break;
  }
  UART0_TXByte("\r\n");
}

/**
 *   Processes a visitor entry when SW1 (P1.24) is pressed.
 *         Checks capacity, reads a 6-character ID from the keypad, validates it
 *         against ID_ARRAY, blocks duplicates, stores the RTC entry timestamp,
 *         and reports status on both 16x2 LCD and UART0.
 */
void entry_mode(void) {
  char str[7];            /* Buffer for 6-character entered ID + null byte    */
  char key1;              /* Current key pressed on 4x4 matrix keypad         */
  int h;                  /* Loop index for redrawing ID characters after '*' */
  int j;                  /* Loop index for checking active inside visitors   */
  int i;                  /* Loop index for keypad input and ID_ARRAY search  */
  int found = -1;         /* Index in ID_ARRAY if valid & not inside; else -1 */
  int already_inside = 0; /* Flag set to 1 if visitor is already checked in   */

  /* Step 1: Reject entry immediately if RAM capacity (10 visitors) is full */
  if (l >= 10) {
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("GATE FULL");
    UART0_TXByte("\r\n------------------------------------------\r\n");
    UART0_TXByte("GATE FULL\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    delay_s(1);
    return;
  }

  /* Step 2: Prompt user to enter 6-character Visitor ID on Line 2 */
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("Enter_ID:A00BC0");
  lcd_cmd(0xc0);

  /* Read exactly 6 characters from keypad; '*' acts as backspace */
  i = 0;
  while (i < 6) {
    key1 = find_key(); /* Wait for debounced key press & release   */

    if (key1 == '*') { /* Backspace: erase last entered character  */
      if (i > 0) {
        i--;
        str[i] = '\0';
        lcd_cmd(0x01); /* Redraw prompt and remaining characters   */
        lcd_cmd(0x80);
        lcd_str("Enter_ID:A00BC0");
        lcd_cmd(0xc0);
        h = 0;
        while (h < i) {
          lcd_data((unsigned char)str[h]);
          h++;
        }
      }
      continue;
    }

    str[i] = key1; /* Store character in ID buffer             */
    lcd_data((unsigned char)str[i]); /* Echo character on LCD Line 2 */
    i++;
  }
  str[6] = '\0'; /* Null-terminate the 6-character ID string */

  /* Step 3: Validate ID against Flash database and check for duplicate entry */
  for (i = 0; i < (int)ID_COUNT; i++) {
    if (strcmp(ID_ARRAY[i], str) == 0) { /* Match found in authorized ID list */
      for (j = 0; j < l; j++) { /* Scan currently inside records      */
        if (strcmp(old[j].ID, str) == 0) {
          already_inside = 1; /* Visitor is already checked in      */
          break;
        }
      }
      if (!already_inside) {
        found = i; /* Authorized and eligible to enter   */
      }
      break;
    }
  }

  /* Step 4: Execute entry action, duplicate rejection, or invalid ID error */
  if (found >= 0) {
    /* Store ID and snapshot current RTC date/time into active RAM table */
    strcpy(old[l].ID, ID_ARRAY[found]);
    old[l].odate = DOM;
    old[l].omonth = MONTH;
    old[l].oyear = YEAR;
    old[l].osec = SEC;
    old[l].omin = MIN;
    old[l].ohour = HOUR;
    l++; /* Increment active occupancy counter       */

    /* Display confirmation on 16x2 LCD */
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("SUCCESS..");
    lcd_cmd(0xC0);
    lcd_str("ENTRY_CONFIRM");

    /* Transmit timestamped entry audit log over UART0 */
    UART0_TXByte("\r\n");
    UART0_TXByte("ENTRY_CONFIRM=");
    UART0_TXByte(ID_ARRAY[found]);
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("ID:");
    UART0_TXByte(ID_ARRAY[found]);
    UART0_TXByte("\r\n");
    send_time_date();
    UART0_TXByte("INSIDE=");
    UART0_Char((char)((l / 10) + 48)); /* Occupancy tens digit */
    UART0_Char((char)((l % 10) + 48)); /* Occupancy units digit */
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
  } else if (already_inside) {
    /* Reject duplicate check-in for a visitor already inside */
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("ALREADY INSIDE");

    UART0_TXByte("\r\n------------------------------------------\r\n");
    UART0_TXByte("ALREADY INSIDE: ");
    UART0_TXByte(str);
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
    delay_s(1);
  } else {
    /* Reject unknown/unauthorized Visitor ID */
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("ID:");
    UART0_TXByte(str);
    UART0_TXByte(" NOT FOUND, FAILED\r\n");
    send_time_date();
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte(str);
    UART0_TXByte("\r\n");
    UART0_TXByte("INVALID ID\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");

    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("INVALID ID");
    delay_s(1);
  }

  delay_s(1); /* Brief display hold before returning      */
}
