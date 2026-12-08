/**
 * @file    admin_mode.c
 * @brief   Password-protected Administrator Mode, RTC editing, and LCD clock.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

int i;           /* Shared digit limit counter for keypad input  */
char k;          /* Shared key buffer returned by find_key()     */
int pass = 1111; /* Predefined 4-digit Administrator password    */
char day[][7] = {"SUN",   "MON", "TUES", "WEDNES",
                 "THURS", "FRI", "SATUR"}; /* Weekdays */

/**
 * @brief Sequentially updates Weekday, Time (HH:MM:SS), and Date (YYYY/MM/DD).
 */
void update_RTC(void) {  /* Begin full RTC update helper                 */
  lcd_cmd(0x01);         /* Clear LCD display                            */
  lcd_cmd(0x80);         /* Move cursor to Line 1, Column 0              */
  lcd_str("update_rtc"); /* Display RTC update banner                    */
  delay_s(2);            /* Wait ~2 seconds before first prompt          */

  update_day();   /* Update Day of Week (DOW: 0-6)                */
  update_time();  /* Update Hour, Minute, and Second              */
  update_dates(); /* Update Year, Month, and Day of Month         */
} /* End of update_RTC()                          */

/**
 * @brief Sequentially updates Year, Month, and Day of Month in the RTC.
 */
void update_dates(void) { /* Begin full date update helper                */
  update_year();          /* Update Year first (for leap-year Feb check)  */
  update_month();         /* Update Month second (for month day limit)    */
  update_date();          /* Update Day of Month with calendar validation */
} /* End of update_dates()                        */

/**
 * @brief Prompts for and validates a 4-digit Year (2000 - 2099) into RTC YEAR.
 */
void update_year(void) { /* Begin RTC Year update function               */
j:                       /* Label to re-prompt on invalid year input     */
  lcd_cmd(0x01);         /* Clear LCD display                            */
  lcd_cmd(0x80);         /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_year"); /* Display year entry prompt                    */
  i = 5;                 /* Allow up to 4 digits + '#' confirmation      */
  lcd_cmd(0xc0);         /* Move cursor to Line 2, Column 0              */
  YEAR = 0;              /* Clear RTC YEAR register before accumulating  */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from 4x4 keypad           */

    if (k == '*') {       /* Check if backspace ('*') key was pressed     */
      if (i < 5) {        /* Only erase if at least 1 digit entered       */
        YEAR = YEAR / 10; /* Drop least significant digit from YEAR       */
        i++;              /* Restore 1 digit slot                         */
        lcd_cmd(0x01);    /* Clear LCD to refresh prompt & partial year   */
        lcd_cmd(0x80);    /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_year"); /* Redraw year prompt */
        lcd_cmd(0xc0);     /* Move cursor to Line 2, Column 0              */
        lcd_int_num(YEAR); /* Display remaining digits of YEAR             */
      } /* End non-empty backspace check                */
      continue; /* Skip rest of loop and read next key          */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish year input early                      */
    } else {        /* Otherwise process digit/non-digit key        */
      if (k >= '0' && k <= '9') {   /* Accept numeric digits '0'-'9' only   */
        lcd_data((unsigned char)k); /* Echo entered digit on LCD Line 2 */
        YEAR = (YEAR * 10) +
               (k - '0'); /* Shift previous digits and add new digit      */
        i--;              /* Decrement remaining digit count              */
      } else {            /* Ignore non-numeric keys ('A'..'D')           */
        continue;         /* Continue waiting for valid digit             */
      } /* End digit validation check                   */
    } /* End confirm vs digit branch                  */
  } /* End year keypad input loop                   */

  if (YEAR < 2000 || YEAR > 2099) { /* Reject years outside 2000..2099 range */
    YEAR = 0;      /* Reset invalid YEAR register                  */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("enter_valid_year"); /* Show invalid year error message */
    delay_s(1); /* Hold error for ~1 second                     */
    goto j;     /* Re-prompt for valid year                     */
  } /* End year range check                         */

  lcd_cmd(0x01);           /* Clear LCD display                            */
  lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
  lcd_str("YEAR_updated"); /* Show year update confirmation                */
  lcd_cmd(0xc0);           /* Move cursor to Line 2, Column 0              */
  lcd_int_num(YEAR);       /* Display confirmed 4-digit YEAR               */
  delay_s(2);              /* Hold confirmation for ~2 seconds             */
} /* End of update_year()                         */

/**
 * @brief Prompts for and validates Month (1 - 12) into RTC MONTH register.
 */
void update_month(void) { /* Begin RTC Month update function              */
j:                        /* Label to re-prompt on invalid month input    */
  lcd_cmd(0x01);          /* Clear LCD display                            */
  lcd_cmd(0x80);          /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_month_1-12"); /* Display month entry prompt (1-12) */
  i = 3;         /* Allow up to 2 digits + '#' confirmation      */
  lcd_cmd(0xc0); /* Move cursor to Line 2, Column 0              */
  MONTH = 0;     /* Clear RTC MONTH register before accumulating */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {         /* Check if backspace ('*') key was pressed     */
      if (i < 3) {          /* Only erase if at least 1 digit entered       */
        MONTH = MONTH / 10; /* Drop last digit from MONTH                   */
        i++;                /* Restore 1 digit slot                         */
        lcd_cmd(0x01);      /* Clear LCD to redraw prompt & partial month   */
        lcd_cmd(0x80);      /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_month_1-12"); /* Redraw month prompt */
        lcd_cmd(0xc0);      /* Move cursor to Line 2, Column 0              */
        lcd_int_num(MONTH); /* Display remaining digit of MONTH             */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish month input early                     */
    } else {        /* Otherwise process digit/non-digit key        */
      if (k >= '0' && k <= '9') {   /* Accept numeric digits '0'-'9' only   */
        lcd_data((unsigned char)k); /* Echo digit on LCD Line 2 */
        MONTH =
            (MONTH * 10) + (k - '0'); /* Append digit to MONTH accumulator */
        i--;      /* Decrement remaining digit count              */
      } else {    /* Ignore non-numeric keys                      */
        continue; /* Continue waiting for digit                   */
      } /* End digit validation                         */
    } /* End confirm vs digit branch                  */
  } /* End month keypad input loop                  */

  if (MONTH < 1 || MONTH > 12) { /* Reject months outside 1..12 range */
    MONTH = 0;     /* Reset invalid MONTH register                 */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("enter_valid_mont"); /* Display invalid month error */
    delay_s(2); /* Hold error for ~2 seconds                    */
    goto j;     /* Re-prompt for valid month                    */
  } /* End month range check                        */

  lcd_cmd(0x01);            /* Clear LCD display                            */
  lcd_cmd(0x80);            /* Move cursor to Line 1, Column 0              */
  lcd_str("MONTH_updated"); /* Show month update confirmation               */
  lcd_cmd(0xc0);            /* Move cursor to Line 2, Column 0              */
  lcd_data((unsigned char)((MONTH / 10) + 48)); /* Display month tens digit */
  lcd_data((unsigned char)((MONTH % 10) + 48)); /* Display month units digit */
  delay_s(2); /* Hold confirmation for ~2 seconds             */
} /* End of update_month()                        */

/**
 * @brief Prompts for and validates Day of Month (1 - max_date) into RTC DOM.
 */
void update_date(void) { /* Begin RTC Date (DOM) update function         */
  int max_date;          /* Maximum valid day count for current MONTH    */

  if (MONTH == 1 || MONTH == 3 || MONTH == 5 || MONTH == 7 ||
      MONTH == 8 ||                 /* 31-day months part 1 */
      MONTH == 10 || MONTH == 12) { /* Check 31-day calendar months part 2 */
    max_date = 31; /* Set maximum valid date to 31                 */
  } else if (MONTH == 4 || MONTH == 6 || MONTH == 9 ||
             MONTH == 11) { /* 30-day months */
    max_date = 30;          /* Set maximum valid date to 30                 */
  } else {                  /* Else MONTH == 2 (February)                   */
    if ((YEAR % 400 == 0) ||
        (YEAR % 4 == 0 && YEAR % 100 != 0)) /* Leap year test    */
      max_date = 29; /* Leap year February has 29 days               */
    else             /* Common year February                         */
      max_date = 28; /* Non-leap year February has 28 days           */
  } /* End month max-date calculation               */

j:                          /* Label to re-prompt on invalid date input     */
  lcd_cmd(0x01);            /* Clear LCD display                            */
  lcd_cmd(0x80);            /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_date_1-"); /* Display date prompt prefix                   */
  lcd_data(
      (unsigned char)((max_date / 10) + 48)); /* Append max_date tens digit */
  lcd_data(
      (unsigned char)((max_date % 10) + 48)); /* Append max_date units digit */

  i = 3;         /* Allow up to 2 digits + '#' confirmation      */
  lcd_cmd(0xc0); /* Move cursor to Line 2, Column 0              */
  DOM = 0;       /* Clear RTC DOM register before accumulating   */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {     /* Check if backspace ('*') key was pressed     */
      if (i < 3) {      /* Only erase if at least 1 digit entered       */
        DOM = DOM / 10; /* Drop last digit from DOM                     */
        i++;            /* Restore 1 digit slot                         */
        lcd_cmd(0x01);  /* Clear LCD to redraw prompt & partial date    */
        lcd_cmd(0x80);  /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_date_1-"); /* Redraw date prompt prefix */
        lcd_data((unsigned char)((max_date / 10) +
                                 48)); /* Redraw max_date tens digit  */
        lcd_data((unsigned char)((max_date % 10) +
                                 48)); /* Redraw max_date units digit */
        lcd_cmd(0xc0);    /* Move cursor to Line 2, Column 0              */
        lcd_int_num(DOM); /* Display remaining digit of DOM               */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish date input early                      */
    } else if (k >= '0' && k <= '9') { /* Accept numeric digits '0'-'9' */
      lcd_data((unsigned char)k);      /* Echo digit on LCD Line 2      */
      DOM = (DOM * 10) + (k - '0');    /* Append digit to DOM accumulator    */
      i--; /* Decrement remaining digit count              */
    } /* End key handling branch                      */
  } /* End date keypad input loop                   */

  if (DOM < 1 || DOM > max_date) { /* Reject date outside 1..max_date range */
    DOM = 0;       /* Reset invalid DOM register                   */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("enter_valid_date"); /* Display invalid date error */
    delay_s(2); /* Hold error for ~2 seconds                    */
    goto j;     /* Re-prompt for valid date                     */
  } /* End date range check                         */

  lcd_cmd(0x01);           /* Clear LCD display                            */
  lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
  lcd_str("DATE_updated"); /* Show date update confirmation                */
  lcd_cmd(0xc0);           /* Move cursor to Line 2, Column 0              */
  lcd_data((unsigned char)((DOM / 10) + 48)); /* Display DOM tens digit */
  lcd_data((unsigned char)((DOM % 10) + 48)); /* Display DOM units digit */
  delay_s(2); /* Hold confirmation for ~2 seconds             */
} /* End of update_date()                         */

/**
 * @brief Prompts for Day of Week (0 = SUN .. 6 = SATUR) and updates RTC DOW.
 */
void update_day(void) {     /* Begin RTC Day-of-Week update function        */
  lcd_cmd(0x01);            /* Clear LCD display                            */
  lcd_cmd(0x80);            /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_day_0-6"); /* Display weekday index prompt (0-6)           */
  i = 2;                    /* Allow 1 weekday digit + '#' confirmation     */
  lcd_cmd(0xc0);            /* Move cursor to Line 2, Column 0              */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish weekday input early                   */
    } else {        /* Otherwise validate weekday digit             */
      if (k >= '0' && k <= '6') {   /* Accept only digits '0' through '6'   */
        lcd_data((unsigned char)k); /* Echo entered weekday digit on LCD */
        DOW = k - 48; /* Convert ASCII ('0'-'6') to DOW (0-6)         */
        i--;          /* Decrement remaining input slot               */
      } else {        /* Ignore keys outside '0'..'6'                 */
        continue;     /* Wait for valid weekday key                   */
      } /* End weekday digit range check                */
    } /* End confirm vs digit branch                  */
  } /* End weekday keypad input loop                */

  lcd_cmd(0x01);          /* Clear LCD display                            */
  lcd_cmd(0x80);          /* Move cursor to Line 1, Column 0              */
  lcd_str("day_updated"); /* Show weekday update confirmation             */
  lcd_cmd(0xc0);          /* Move cursor to Line 2, Column 0              */
  lcd_str(day[DOW]);      /* Display weekday string ("SUN".."SATUR")      */
  delay_s(2);             /* Hold confirmation for ~2 seconds             */
} /* End of update_day()                          */

/**
 * @brief Sequentially updates RTC Hour, Minute, and Second registers.
 */
void update_time(void) { /* Begin full time update helper                */
  update_hour();         /* Update RTC HOUR (0-12)                       */
  update_minut();        /* Update RTC MIN (0-59)                        */
  update_sec();          /* Update RTC SEC (0-59)                        */
} /* End of update_time()                         */

/**
 * @brief Prompts for and validates Hour (0 - 12) into RTC HOUR register.
 */
void update_hour(void) {      /* Begin RTC Hour update function               */
j:                            /* Label to re-prompt on invalid hour input     */
  lcd_cmd(0x01);              /* Clear LCD display                            */
  lcd_cmd(0x80);              /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_hour_0-12"); /* Display hour entry prompt                    */
  i = 3;                      /* Allow up to 2 digits + '#' confirmation      */
  lcd_cmd(0xc0);              /* Move cursor to Line 2, Column 0              */
  HOUR = 0;                   /* Clear RTC HOUR register before accumulating  */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {       /* Check if backspace ('*') key was pressed     */
      if (i < 3) {        /* Only erase if at least 1 digit entered       */
        HOUR = HOUR / 10; /* Drop last digit from HOUR                    */
        i++;              /* Restore 1 digit slot                         */
        lcd_cmd(0x01);    /* Clear LCD to redraw prompt & partial hour    */
        lcd_cmd(0x80);    /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_hour_0-12"); /* Redraw hour prompt */
        lcd_cmd(0xc0);     /* Move cursor to Line 2, Column 0              */
        lcd_int_num(HOUR); /* Display remaining digit of HOUR              */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish hour input early                      */
    } else {        /* Otherwise process digit/non-digit key        */
      if (k >= '0' && k <= '9') {       /* Accept numeric digits '0'-'9' only       */
        lcd_data((unsigned char)k);     /* Echo digit on LCD Line 2     */
        HOUR = (HOUR * 10) + (k - '0'); /* Append digit to HOUR accumulator */
        i--;      /* Decrement remaining digit count              */
      } else {    /* Ignore non-numeric keys                      */
        continue; /* Continue waiting for valid digit             */
      } /* End digit validation                         */
    } /* End confirm vs digit branch                  */
  } /* End hour keypad input loop                   */

  if (HOUR >= 13) { /* Reject hour values > 12                      */
    HOUR = 0;       /* Reset invalid HOUR register                  */
    lcd_cmd(0x01);  /* Clear LCD display                            */
    lcd_cmd(0x80);  /* Move cursor to Line 1, Column 0              */
    lcd_str("enter_valid_HOUR"); /* Display invalid hour error */
    delay_s(2); /* Hold error for ~2 seconds                    */
    goto j;     /* Re-prompt for valid hour                     */
  } /* End hour range check                         */

  lcd_cmd(0x01);           /* Clear LCD display                            */
  lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
  lcd_str("HOUR updated"); /* Show hour update confirmation                */
  lcd_cmd(0xc0);           /* Move cursor to Line 2, Column 0              */
  lcd_data((unsigned char)((HOUR / 10) + 48)); /* Display hour tens digit */
  lcd_data((unsigned char)((HOUR % 10) + 48)); /* Display hour units digit */
  delay_s(2); /* Hold confirmation for ~2 seconds             */
} /* End of update_hour()                         */

/**
 * @brief Prompts for and validates Minute (0 - 59) into RTC MIN register.
 */
void update_minut(void) {    /* Begin RTC Minute update function             */
j:                           /* Label to re-prompt on invalid minute input   */
  lcd_cmd(0x01);             /* Clear LCD display                            */
  lcd_cmd(0x80);             /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_min_0-59"); /* Display minute entry prompt                  */
  i = 3;                     /* Allow up to 2 digits + '#' confirmation      */
  lcd_cmd(0xc0);             /* Move cursor to Line 2, Column 0              */
  MIN = 0;                   /* Clear RTC MIN register before accumulating   */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {     /* Check if backspace ('*') key was pressed     */
      if (i < 3) {      /* Only erase if at least 1 digit entered       */
        MIN = MIN / 10; /* Drop last digit from MIN                     */
        i++;            /* Restore 1 digit slot                         */
        lcd_cmd(0x01);  /* Clear LCD to redraw prompt & partial minute  */
        lcd_cmd(0x80);  /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_min_0-59"); /* Redraw minute prompt */
        lcd_cmd(0xc0);    /* Move cursor to Line 2, Column 0              */
        lcd_int_num(MIN); /* Display remaining digit of MIN               */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish minute input early                    */
    } else {        /* Otherwise process digit/non-digit key        */
      if (k >= '0' && k <= '9') {     /* Accept numeric digits '0'-'9' only     */
        lcd_data((unsigned char)k);   /* Echo digit on LCD Line 2   */
        MIN = (MIN * 10) + (k - '0'); /* Append digit to MIN accumulator */
        i--;      /* Decrement remaining digit count              */
      } else {    /* Ignore non-numeric keys                      */
        continue; /* Continue waiting for valid digit             */
      } /* End digit validation                         */
    } /* End confirm vs digit branch                  */
  } /* End minute keypad input loop                 */

  if (MIN >= 60) { /* Reject minute values >= 60                   */
    MIN = 0;       /* Reset invalid MIN register                   */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("enter_valid_MIN"); /* Display invalid minute error */
    delay_s(2); /* Hold error for ~2 seconds                    */
    goto j;     /* Re-prompt for valid minute                   */
  } /* End minute range check                       */

  lcd_cmd(0x01);          /* Clear LCD display                            */
  lcd_cmd(0x80);          /* Move cursor to Line 1, Column 0              */
  lcd_str("MIN_updated"); /* Show minute update confirmation              */
  lcd_cmd(0xc0);          /* Move cursor to Line 2, Column 0              */
  lcd_data((unsigned char)((MIN / 10) + 48)); /* Display minute tens digit */
  lcd_data((unsigned char)((MIN % 10) + 48)); /* Display minute units digit */
  delay_s(2); /* Hold confirmation for ~2 seconds             */
} /* End of update_minut()                        */

/**
 * @brief Prompts for and validates Second (0 - 59) into RTC SEC register.
 */
void update_sec(void) { /* Begin RTC Second update function             */
  int tsec;             /* Local seconds accumulator before committing  */

j:                           /* Label to re-prompt on invalid second input   */
  tsec = 0;                  /* Initialize local second accumulator to 0     */
  lcd_cmd(0x01);             /* Clear LCD display                            */
  lcd_cmd(0x80);             /* Move cursor to Line 1, Column 0              */
  lcd_str("enter_sec_0-59"); /* Display second entry prompt                  */
  i = 3;                     /* Allow up to 2 digits + '#' confirmation      */
  lcd_cmd(0xc0);             /* Move cursor to Line 2, Column 0              */
  SEC = 0;                   /* Clear RTC SEC register                       */

  while (i) {       /* Loop while remaining input slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {       /* Check if backspace ('*') key was pressed     */
      if (i < 3) {        /* Only erase if at least 1 digit entered       */
        tsec = tsec / 10; /* Drop last digit from tsec                    */
        i++;              /* Restore 1 digit slot                         */
        lcd_cmd(0x01);    /* Clear LCD to redraw prompt & partial second  */
        lcd_cmd(0x80);    /* Move cursor to Line 1, Column 0              */
        lcd_str("enter_sec_0-59"); /* Redraw second prompt */
        lcd_cmd(0xc0);     /* Move cursor to Line 2, Column 0              */
        lcd_int_num(tsec); /* Display remaining digit of tsec              */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Finish second input early                    */
    } else {        /* Otherwise process digit/non-digit key        */
      if ((k >= '0') && (k <= '9')) {   /* Accept numeric digits '0'-'9' only   */
        lcd_data((unsigned char)k);     /* Echo digit on LCD Line 2     */
        tsec = (tsec * 10) + (k - '0'); /* Append digit to tsec accumulator */
        i--;      /* Decrement remaining digit count              */
      } else {    /* Ignore non-numeric keys                      */
        continue; /* Continue waiting for valid digit             */
      } /* End digit validation                         */
    } /* End confirm vs digit branch                  */
  } /* End second keypad input loop                 */

  if (tsec >= 60) { /* Reject second values >= 60                   */
    tsec = 0;       /* Reset invalid second accumulator             */
    lcd_cmd(0x01);  /* Clear LCD display                            */
    lcd_cmd(0x80);  /* Move cursor to Line 1, Column 0              */
    lcd_str("enter valid SEC"); /* Display invalid second error */
    delay_s(2); /* Hold error for ~2 seconds                    */
    goto j;     /* Re-prompt for valid second                   */
  } /* End second range check                       */

  SEC = tsec; /* Commit validated second value into RTC SEC   */

  lcd_cmd(0x01);          /* Clear LCD display                            */
  lcd_cmd(0x80);          /* Move cursor to Line 1, Column 0              */
  lcd_str("SEC updated"); /* Show second update confirmation              */
  lcd_cmd(0xc0);          /* Move cursor to Line 2, Column 0              */
  lcd_data((unsigned char)((SEC / 10) + 48)); /* Display second tens digit */
  lcd_data((unsigned char)((SEC % 10) + 48)); /* Display second units digit */
  delay_s(2); /* Hold confirmation for ~2 seconds             */
} /* End of update_sec()                          */

/**
 * @brief Displays live RTC time, weekday, and date on the 16x2 LCD.
 */
void print(void) { /* Begin idle LCD RTC clock display function    */
  lcd_cmd(0x80);   /* Move cursor to Line 1, Column 0              */
  lcd_data((unsigned char)((HOUR / 10) + 48)); /* Display hour tens digit */
  lcd_data((unsigned char)((HOUR % 10) + 48)); /* Display hour units digit */
  lcd_data(':'); /* Display colon separator                      */
  lcd_data((unsigned char)((MIN / 10) + 48)); /* Display minute tens digit */
  lcd_data((unsigned char)((MIN % 10) + 48)); /* Display minute units digit */
  lcd_data(':'); /* Display colon separator                      */
  lcd_data((unsigned char)((SEC / 10) + 48)); /* Display second tens digit */
  lcd_data((unsigned char)((SEC % 10) + 48)); /* Display second units digit */

  lcd_cmd(0x89);     /* Move cursor to Line 1, Column 9              */
  lcd_str(day[DOW]); /* Display weekday string from day[] array      */

  lcd_cmd(0xc0); /* Move cursor to Line 2, Column 0              */
  lcd_data(
      (unsigned char)((DOM / 10) + 48)); /* Display day-of-month tens digit */
  lcd_data(
      (unsigned char)((DOM % 10) + 48)); /* Display day-of-month units digit */
  lcd_data('/'); /* Display slash separator                      */
  lcd_data((unsigned char)((MONTH / 10) + 48)); /* Display month tens digit */
  lcd_data((unsigned char)((MONTH % 10) + 48)); /* Display month units digit */
  lcd_data('/');     /* Display slash separator                      */
  lcd_int_num(YEAR); /* Display 4-digit year                         */
  delay_s(1);        /* Wait ~1 second between LCD clock refreshes   */
} /* End of print()                               */

/**
 * @brief Authenticates Admin Mode (pass = 1111) and executes RTC menu options.
 */
void menu(void) { /* Begin EINT1-triggered Admin Menu function    */
  char ch;        /* Selected menu option key ('1'..'5')          */
  int cnt = 0;    /* Consecutive wrong admin password attempts    */
  int temp = 0;   /* Entered admin password accumulator           */
  int l_cnt;      /* Temp copy of temp to redraw '*' on backspace */

  i = 5; /* Allow up to 4 digits + '#' confirmation      */

  UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print divider */
  UART0_TXByte(
      "               ADMIN REQU                 \r\n"); /* Log admin req */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print divider */
  UART0_TXByte(
      "------------------------------------------\r\n"); /* Print divider */

  lcd_cmd(0x01);         /* Clear LCD display                            */
  lcd_cmd(0x80);         /* Move cursor to Line 1, Column 0              */
  lcd_str("ADMIN_MODE"); /* Briefly show Admin Mode entry banner         */

a:                           /* Label to re-prompt for admin password        */
  lcd_cmd(0x01);             /* Clear LCD display                            */
  lcd_cmd(0x80);             /* Move cursor to Line 1, Column 0              */
  lcd_str("ADMIN_ENT_PASS"); /* Prompt administrator to enter password       */
  lcd_cmd(0xc0);             /* Move cursor to Line 2, Column 0              */
  delay_ms(2);               /* Brief 2 ms LCD settle delay                  */

  while (i) {       /* Loop while remaining digit slots > 0         */
    k = find_key(); /* Read debounced key from keypad               */

    if (k == '*') {       /* Check if backspace ('*') key was pressed     */
      if (i < 5) {        /* Only erase if at least 1 digit entered       */
        temp = temp / 10; /* Drop last digit from password accumulator    */
        i++;              /* Restore 1 digit slot                         */
        lcd_cmd(0x01);    /* Clear LCD to redraw prompt & remaining '*'   */
        lcd_cmd(0x80);    /* Move cursor to Line 1, Column 0              */
        lcd_str("ADMIN_ENT_PASS"); /* Redraw admin password prompt */
        lcd_cmd(0xc0);   /* Move cursor to Line 2, Column 0              */
        l_cnt = temp;    /* Copy remaining digits to l_cnt               */
        while (l_cnt) {  /* Loop once per remaining entered digit        */
          lcd_data('*'); /* Display masked '*' on LCD                    */
          l_cnt /= 10;   /* Shift decimal digits right                   */
        } /* End '*' redraw loop                          */
      } /* End non-empty backspace check                */
      continue; /* Continue reading next key                    */
    } /* End '*' backspace check                      */

    if (k == '#') { /* Check if confirm ('#') key was pressed       */
      break;        /* Exit password input loop                     */
    } /* End '#' confirm check                        */

    if (k >= '0' && k <= '9') { /* Accept numeric digits '0'-'9' only */
      lcd_data('*'); /* Mask entered digit with '*' on LCD           */
      temp = (temp * 10) +
             (k - '0'); /* Append numeric digit to temp accumulator     */
      i--;              /* Decrement remaining digit count              */
    } /* End numeric digit check                      */
  } /* End admin password input loop                */

  if (temp == pass) {     /* Compare entered password with pass (1111)    */
    UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("ENTER ADMIN MODE\r\n"); /* Log successful Admin Mode entry */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte("old\r\n"); /* Label pre-edit RTC snapshot as "old"         */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */
    send_time_date(); /* Send pre-edit RTC TIME/DATE/DAY over UART0   */
    UART0_TXByte(
        "------------------------------------------\r\n"); /* Print divider */

    lcd_cmd(0x01);           /* Clear LCD display                            */
    lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
    lcd_str("correct_pass"); /* Confirm admin authentication on LCD          */
    cnt = 0;                 /* Reset failed attempt counter                 */
    delay_s(1);              /* Hold confirmation for ~1 second              */
  } else {                   /* Else entered admin password is wrong         */
    temp = 0;                /* Reset password accumulator                   */
    cnt++;                   /* Increment consecutive wrong attempt count    */
    lcd_cmd(0x01);           /* Clear LCD display                            */
    lcd_cmd(0x80);           /* Move cursor to Line 1, Column 0              */
    lcd_str("wrong_pass");   /* Display wrong password prefix                */
    lcd_data((unsigned char)(cnt + 48)); /* Display attempt number in ASCII */
    lcd_str("time"); /* Append "time" suffix                         */
    delay_s(1);      /* Hold error for ~1 second                     */

    if (cnt == 3) {         /* Check if 3 wrong admin attempts occurred     */
      lcd_cmd(0x01);        /* Clear LCD display                            */
      lcd_cmd(0x80);        /* Move cursor to Line 1, Column 0              */
      lcd_str("auth fail"); /* Show authentication failure on LCD           */

      UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
      send_time_date(); /* Timestamp authentication failure on UART0    */
      UART0_TXByte(
          "AUTHENTICATION FAIL\r\n"); /* Log failure event over UART0        */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
    } /* End 3-attempt failure log check              */

    delay_s(1); /* Pause ~1 second before retry                 */
    i = 5;      /* Reset keypad input digit allowance           */
    goto a;     /* Re-prompt for administrator password         */
  } /* End admin password verification block        */

  while (1) {      /* Admin RTC configuration menu loop            */
    lcd_cmd(0x01); /* Clear LCD display                            */
    lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
    lcd_str("1=rtc 2=day 3=ex"); /* Display menu options 1, 2, 3 on Line 1 */
    lcd_cmd(0xc0);            /* Move cursor to Line 2, Column 0              */
    lcd_str("4=date 5=time"); /* Display menu options 4, 5 on Line 2          */
    ch = find_key();          /* Wait for operator's menu selection key       */

    switch (ch) {   /* Dispatch based on selected menu option       */
    case '1':       /* Option '1': Update full RTC (Day/Time/Date)  */
      update_RTC(); /* Call update_RTC()                            */
      break;        /* Return to Admin Menu                         */

    case '2':       /* Option '2': Update Day of Week only          */
      update_day(); /* Call update_day()                            */
      break;        /* Return to Admin Menu                         */

    case '3':               /* Option '3': Log new RTC and exit Admin Mode  */
      UART0_TXByte("\r\n"); /* Send leading newline over UART0              */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
      UART0_TXByte("new\r\n"); /* Label post-edit RTC snapshot as "new" */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
      UART0_TXByte(
          "------------------------------------------\r\n"); /* Divider     */
      send_time_date(); /* Send updated RTC TIME/DATE/DAY over UART0    */
      UART0_TXByte(
          "------------------------------------------\r\n\r\n"); /* Divider */
      delay_s(1); /* Wait ~1 second before returning              */
      return;     /* Exit menu() back into EINT1 ISR              */

    case '4':         /* Option '4': Update Date (Year/Month/DOM)     */
      update_dates(); /* Call update_dates()                          */
      break;          /* Return to Admin Menu                         */

    case '5':        /* Option '5': Update Time (Hour/Min/Sec)       */
      update_time(); /* Call update_time()                           */
      break;         /* Return to Admin Menu                         */

    default:         /* Any other key is invalid in Admin Menu       */
      lcd_cmd(0x01); /* Clear LCD display                            */
      lcd_cmd(0x80); /* Move cursor to Line 1, Column 0              */
      lcd_str("enter valid inp"); /* Show invalid input prompt */
      delay_s(1); /* Hold error for ~1 second                     */
      break;      /* Return to Admin Menu                         */
    } /* End menu option switch                       */
  } /* End Admin Menu loop                          */
} /* End of menu()                                */
