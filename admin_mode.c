/**
 *     admin_mode.c
 *    Password-protected Administrator Mode, RTC editing, and LCD clock.
 *
 * Implements the EINT1-triggered Admin Menu (password = 1111), live RTC
 * display on the 16x2 LCD, and validated editing of Year (2000-2099),
 * Month (1-12), leap-year-aware Date (1-28/29/30/31), Day of Week (0-6),
 * Hour (0-12), Minute (0-59), and Second (0-59).
 */

#include "smart_gate.h"

int i;           /* Shared digit counter for keypad input loops              */
char k;          /* Shared character buffer for keypad key presses           */
int pass = 1111; /* Predefined 4-digit Administrator password                */

/* Weekday display strings indexed by RTC DOW register (0 = SUN .. 6 = SATUR) */
char day[][7] = {"SUN", "MON", "TUES", "WEDNES", "THURS", "FRI", "SATUR"};

/*----------------------------------------------------------------------------
 * Update Full RTC (Day -> Time -> Date)
 *----------------------------------------------------------------------------*/

/**
 *  Sequentially updates Weekday, Time (HH:MM:SS), and Date (YYYY/MM/DD).
 */
void update_RTC(void) {
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("update_rtc");
  delay_s(2);

  update_day();   /* Step 1: Set Day of Week (0-6)            */
  update_time();  /* Step 2: Set Hour, Minute, Second         */
  update_dates(); /* Step 3: Set Year, Month, Day of Month    */
}

/*----------------------------------------------------------------------------
 * Update Date (Year -> Month -> Date)
 *----------------------------------------------------------------------------*/

/**
 *  Sequentially updates Year, Month, and Day of Month in the RTC.
 */
void update_dates(void) {
  update_year();  /* Set Year first (needed for leap check)   */
  update_month(); /* Set Month second (determines max days)   */
  update_date();  /* Set Day of Month with calendar validation*/
}

/**
 *  Prompts for and validates a 4-digit Year (2000 - 2099) into RTC YEAR.
 */
void update_year(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_year");
  i = 5; /* Up to 4 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  YEAR = 0; /* Reset RTC YEAR accumulator before input  */

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace: remove last entered digit     */
      if (i < 5) {
        YEAR = YEAR / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_year");
        lcd_cmd(0xc0);
        lcd_int_num(YEAR);
      }
      continue;
    }

    if (k == '#') { /* '#' confirms Year entry                  */
      break;
    } else {
      if (k >= '0' && k <= '9') { /* Accept numeric digits only               */
        lcd_data((unsigned char)k);
        YEAR = (YEAR * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

  /* Reject years outside the valid 2000-2099 window */
  if (YEAR < 2000 || YEAR > 2099) {
    YEAR = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter_valid_year");
    delay_s(1);
    goto j;
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("YEAR_updated");
  lcd_cmd(0xc0);
  lcd_int_num(YEAR);
  delay_s(2);
}

/**
 * Prompts for and validates Month (1 - 12) into the RTC MONTH register.
 */
void update_month(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_month_1-12");
  i = 3; /* Up to 2 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  MONTH = 0; /* Reset RTC MONTH accumulator              */

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace: remove last digit             */
      if (i < 3) {
        MONTH = MONTH / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_month_1-12");
        lcd_cmd(0xc0);
        lcd_int_num(MONTH);
      }
      continue;
    }

    if (k == '#') { /* '#' confirms Month entry                 */
      break;
    } else {
      if (k >= '0' && k <= '9') {
        lcd_data((unsigned char)k);
        MONTH = (MONTH * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

  /* Reject months outside 1-12 */
  if (MONTH < 1 || MONTH > 12) {
    MONTH = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter_valid_mont");
    delay_s(2);
    goto j;
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("MONTH_updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((MONTH / 10) + 48));
  lcd_data((unsigned char)((MONTH % 10) + 48));
  delay_s(2);
}

/**
 *Prompts for and validates Day of Month (1 - max_date) into RTC DOM.
 *        Automatically computes max_date for 30/31-day months and leap-year
 * Feb.
 */
void update_date(void) {
  int max_date; /* Maximum valid day for the active MONTH   */

  /* Determine maximum days in month, accounting for Gregorian leap years */
  if (MONTH == 1 || MONTH == 3 || MONTH == 5 || MONTH == 7 || MONTH == 8 ||
      MONTH == 10 || MONTH == 12) {
    max_date = 31;
  } else if (MONTH == 4 || MONTH == 6 || MONTH == 9 || MONTH == 11) {
    max_date = 30;
  } else {
    if ((YEAR % 400 == 0) || (YEAR % 4 == 0 && YEAR % 100 != 0))
      max_date = 29; /* February in a leap year                  */
    else
      max_date = 28; /* February in a common year                */
  }

j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_date_1-");
  lcd_data((unsigned char)((max_date / 10) + 48));
  lcd_data((unsigned char)((max_date % 10) + 48));

  i = 3; /* Up to 2 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  DOM = 0; /* Reset RTC DOM accumulator                */

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace handling                       */
      if (i < 3) {
        DOM = DOM / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_date_1-");
        lcd_data((unsigned char)((max_date / 10) + 48));
        lcd_data((unsigned char)((max_date % 10) + 48));
        lcd_cmd(0xc0);
        lcd_int_num(DOM);
      }
      continue;
    }

    if (k == '#') { /* '#' confirms Date entry                  */
      break;
    } else if (k >= '0' && k <= '9') {
      lcd_data((unsigned char)k);
      DOM = (DOM * 10) + (k - '0');
      i--;
    }
  }

  /* Validate range 1 .. max_date */
  if (DOM < 1 || DOM > max_date) {
    DOM = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter_valid_date");
    delay_s(2);
    goto j;
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("DATE_updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((DOM / 10) + 48));
  lcd_data((unsigned char)((DOM % 10) + 48));
  delay_s(2);
}

/**
 *  Prompts for Day of Week (0 = SUN .. 6 = SATUR) and updates RTC DOW.
 */
void update_day(void) {
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_day_0-6");
  i = 2; /* 1 digit (0-6) + '#' confirmation         */
  lcd_cmd(0xc0);

  while (i) {
    k = find_key();

    if (k == '#') {
      break;
    } else {
      if (k >= '0' && k <= '6') { /* Accept valid weekday indices 0..6 only   */
        lcd_data((unsigned char)k);
        DOW = k - 48; /* Convert ASCII '0'-'6' to integer 0-6     */
        i--;
      } else {
        continue;
      }
    }
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("day_updated");
  lcd_cmd(0xc0);
  lcd_str(day[DOW]); /* Show updated weekday name on LCD         */
  delay_s(2);
}

/*----------------------------------------------------------------------------
 * Update Time (Hour -> Minute -> Second)
 *----------------------------------------------------------------------------*/

/**
 *  Sequentially updates RTC Hour, Minute, and Second registers.
 */
void update_time(void) {
  update_hour();
  update_minut();
  update_sec();
}

/**
 *Prompts for and validates Hour (0 - 12) into the RTC HOUR register.
 */
void update_hour(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_hour_0-12");
  i = 3; /* Up to 2 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  HOUR = 0;

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace handling                       */
      if (i < 3) {
        HOUR = HOUR / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_hour_0-12");
        lcd_cmd(0xc0);
        lcd_int_num(HOUR);
      }
      continue;
    }

    if (k == '#') {
      break;
    } else {
      if (k >= '0' && k <= '9') {
        lcd_data((unsigned char)k);
        HOUR = (HOUR * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

  /* Reject hour values greater than 12 */
  if (HOUR >= 13) {
    HOUR = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter_valid_HOUR");
    delay_s(2);
    goto j;
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("HOUR updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((HOUR / 10) + 48));
  lcd_data((unsigned char)((HOUR % 10) + 48));
  delay_s(2);
}

/**
 * Prompts for and validates Minute (0 - 59) into the RTC MIN register.
 */
void update_minut(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_min_0-59");
  i = 3; /* Up to 2 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  MIN = 0;

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace handling                       */
      if (i < 3) {
        MIN = MIN / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_min_0-59");
        lcd_cmd(0xc0);
        lcd_int_num(MIN);
      }
      continue;
    }

    if (k == '#') {
      break;
    } else {
      if (k >= '0' && k <= '9') {
        lcd_data((unsigned char)k);
        MIN = (MIN * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

  /* Reject minute values >= 60 */
  if (MIN >= 60) {
    MIN = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter_valid_MIN");
    delay_s(2);
    goto j;
  }

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("MIN_updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((MIN / 10) + 48));
  lcd_data((unsigned char)((MIN % 10) + 48));
  delay_s(2);
}

/**
 *Prompts for and validates Second (0 - 59) into the RTC SEC register.
 */
void update_sec(void) {
  int tsec; /* Local accumulator so RTC SEC is written only after validation */

j:
  tsec = 0;
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_sec_0-59");
  i = 3; /* Up to 2 digits + '#' confirmation        */
  lcd_cmd(0xc0);
  SEC = 0;

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace handling                       */
      if (i < 3) {
        tsec = tsec / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("enter_sec_0-59");
        lcd_cmd(0xc0);
        lcd_int_num(tsec);
      }
      continue;
    }

    if (k == '#') {
      break;
    } else {
      if ((k >= '0') && (k <= '9')) {
        lcd_data((unsigned char)k);
        tsec = (tsec * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

  /* Reject second values >= 60 */
  if (tsec >= 60) {
    tsec = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter valid SEC");
    delay_s(2);
    goto j;
  }

  SEC = tsec; /* Commit validated seconds to RTC hardware */

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("SEC updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((SEC / 10) + 48));
  lcd_data((unsigned char)((SEC % 10) + 48));
  delay_s(2);
}

/*----------------------------------------------------------------------------
 * Display Current Time, Day, and Date on 16x2 LCD
 *----------------------------------------------------------------------------*/

/**
 *  Refreshes the idle 16x2 LCD screen with live RTC time, day, and date.
 *        Line 1: HH:MM:SS <DAY>
 *        Line 2: DD/MM/YYYY
 */
void print(void) {
  /* Line 1: HH:MM:SS followed by weekday abbreviation */
  lcd_cmd(0x80);
  lcd_data((unsigned char)((HOUR / 10) + 48));
  lcd_data((unsigned char)((HOUR % 10) + 48));
  lcd_data(':');
  lcd_data((unsigned char)((MIN / 10) + 48));
  lcd_data((unsigned char)((MIN % 10) + 48));
  lcd_data(':');
  lcd_data((unsigned char)((SEC / 10) + 48));
  lcd_data((unsigned char)((SEC % 10) + 48));

  lcd_cmd(0x89); /* Move to Line 1, Column 9 for weekday     */
  lcd_str(day[DOW]);

  /* Line 2: DD/MM/YYYY */
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((DOM / 10) + 48));
  lcd_data((unsigned char)((DOM % 10) + 48));
  lcd_data('/');
  lcd_data((unsigned char)((MONTH / 10) + 48));
  lcd_data((unsigned char)((MONTH % 10) + 48));
  lcd_data('/');
  lcd_int_num(YEAR);
  delay_s(1); /* Refresh approximately once per second    */
}

/*----------------------------------------------------------------------------
 * Administrator Mode Menu (Triggered via EINT1, Password Protected)
 *----------------------------------------------------------------------------*/

/**
 * Authenticates the administrator (pass = 1111) and displays the
 * 5-option RTC configuration menu. Logs request, old RTC, failures, and new RTC
 *        over UART0.
 */
void menu(void) {
  char ch;      /* Menu selection key ('1'..'5')                              */
  int cnt = 0;  /* Consecutive failed admin password attempt counter          */
  int temp = 0; /* Entered admin password accumulator                         */
  int l_cnt;    /* Helper for redrawing '*' mask characters after backspace   */

  i = 5; /* Up to 4 password digits + '#' confirmation                 */

  /* Log Admin Mode entry request to UART0 */
  UART0_TXByte("\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("               ADMIN REQU                 \r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("ADMIN_MODE");

  /* Admin Password Entry Loop */
a:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("ADMIN_ENT_PASS");
  lcd_cmd(0xc0);
  delay_ms(2);

  while (i) {
    k = find_key();

    if (k == '*') { /* Backspace: erase last entered digit      */
      if (i < 5) {
        temp = temp / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("ADMIN_ENT_PASS");
        lcd_cmd(0xc0);
        l_cnt = temp;
        while (l_cnt) { /* Redraw one '*' per remaining digit       */
          lcd_data('*');
          l_cnt /= 10;
        }
      }
      continue;
    }

    if (k == '#') { /* '#' submits entered password             */
      break;
    }

    if (k >= '0' && k <= '9') { /* Accept numeric digits only               */
      lcd_data('*');            /* Mask password character on LCD           */
      temp = (temp * 10) + (k - '0');
      i--;
    }
  }

  /* Verify entered password against predefined admin password (1111) */
  if (temp == pass) {
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("ENTER ADMIN MODE\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("old\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    send_time_date(); /* Record RTC state before any edits        */
    UART0_TXByte("------------------------------------------\r\n");

    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("correct_pass");
    cnt = 0; /* Reset failed-attempt counter             */
    delay_s(1);
  } else {
    /* Incorrect password: display count and log auth fail after 3 attempts */
    temp = 0;
    cnt++;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("wrong_pass");
    lcd_data((unsigned char)(cnt + 48));
    lcd_str("time");
    delay_s(1);

    if (cnt == 3) {
      lcd_cmd(0x01);
      lcd_cmd(0x80);
      lcd_str("auth fail");

      UART0_TXByte("\r\n");
      UART0_TXByte("------------------------------------------\r\n");
      UART0_TXByte("------------------------------------------\r\n");
      send_time_date(); /* Timestamp the authentication failure     */
      UART0_TXByte("AUTHENTICATION FAIL\r\n");
      UART0_TXByte("------------------------------------------\r\n");
    }

    delay_s(1);
    i = 5;
    goto a; /* Re-prompt for administrator password     */
  }

  /*--------------------------------------------------------------------------
   * Administrator RTC Configuration Menu Loop
   *--------------------------------------------------------------------------*/
  while (1) {
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("1=rtc 2=day 3=ex"); /* Line 1 options                         */
    lcd_cmd(0xc0);
    lcd_str("4=date 5=time"); /* Line 2 options                         */
    ch = find_key();

    switch (ch) {
    case '1':
      update_RTC(); /* Option 1: Update Day, Time, and Date     */
      break;

    case '2':
      update_day(); /* Option 2: Update Day of Week only        */
      break;

    case '3':
      /* Option 3: Log new RTC timestamp over UART0 and exit Admin Mode */
      UART0_TXByte("\r\n");
      UART0_TXByte("------------------------------------------\r\n");
      UART0_TXByte("new\r\n");
      UART0_TXByte("------------------------------------------\r\n");
      UART0_TXByte("------------------------------------------\r\n");
      send_time_date();
      UART0_TXByte("------------------------------------------\r\n\r\n");
      delay_s(1);
      return;

    case '4':
      update_dates(); /* Option 4: Update Year, Month, and Date   */
      break;

    case '5':
      update_time(); /* Option 5: Update Hour, Min, and Sec      */
      break;

    default:
      lcd_cmd(0x01);
      lcd_cmd(0x80);
      lcd_str("enter valid inp");
      delay_s(1);
      break;
    }
  }
}
