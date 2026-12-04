#include "smart_gate.h"

int i;
char k;
int pass = 1111;
char day[][7] = {"SUN", "MON", "TUES", "WEDNES", "THURS", "FRI", "SATUR"};

/*----------------------------------------------------------------------------
 * Update Full RTC (Day, Time, Date)
 *----------------------------------------------------------------------------*/
void update_RTC(void) {
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("update_rtc");
  delay_s(2);

  update_day();
  update_time();
  update_dates();
}

/*----------------------------------------------------------------------------
 * Update Date (Year -> Month -> Date)
 *----------------------------------------------------------------------------*/
void update_dates(void) {
  update_year();
  update_month();
  update_date();
}

/* Update Year (2000 - 2099) */
void update_year(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_year");
  i = 5;
  lcd_cmd(0xc0);
  YEAR = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

    if (k == '#') {
      break;
    } else {
      if (k >= '0' && k <= '9') {
        lcd_data((unsigned char)k);
        YEAR = (YEAR * 10) + (k - '0');
        i--;
      } else {
        continue;
      }
    }
  }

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

/* Update Month (1 - 12) */
void update_month(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_month_1-12");
  i = 3;
  lcd_cmd(0xc0);
  MONTH = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

    if (k == '#') {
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

/* Update Day of Month (1 - max_date, leap-year aware) */
void update_date(void) {
  int max_date;

  if (MONTH == 1 || MONTH == 3 || MONTH == 5 || MONTH == 7 || MONTH == 8 ||
      MONTH == 10 || MONTH == 12) {
    max_date = 31;
  } else if (MONTH == 4 || MONTH == 6 || MONTH == 9 || MONTH == 11) {
    max_date = 30;
  } else {
    if ((YEAR % 400 == 0) || (YEAR % 4 == 0 && YEAR % 100 != 0))
      max_date = 29;
    else
      max_date = 28;
  }

j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_date_1-");
  lcd_data((unsigned char)((max_date / 10) + 48));
  lcd_data((unsigned char)((max_date % 10) + 48));

  i = 3;
  lcd_cmd(0xc0);
  DOM = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

    if (k == '#') {
      break;
    } else if (k >= '0' && k <= '9') {
      lcd_data((unsigned char)k);
      DOM = (DOM * 10) + (k - '0');
      i--;
    }
  }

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

/* Update Day of Week (0 = SUN .. 6 = SATUR) */
void update_day(void) {
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_day_0-6");
  i = 2;
  lcd_cmd(0xc0);

  while (i) {
    k = find_key();

    if (k == '#') {
      break;
    } else {
      if (k >= '0' && k <= '6') {
        lcd_data((unsigned char)k);
        DOW = k - 48;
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
  lcd_str(day[DOW]);
  delay_s(2);
}

/*----------------------------------------------------------------------------
 * Update Time (Hour -> Minute -> Second)
 *----------------------------------------------------------------------------*/
void update_time(void) {
  update_hour();
  update_minut();
  update_sec();
}

/* Update Hour (0 - 12) */
void update_hour(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_hour_0-12");
  i = 3;
  lcd_cmd(0xc0);
  HOUR = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

/* Update Minute (0 - 59) */
void update_minut(void) {
j:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_min_0-59");
  i = 3;
  lcd_cmd(0xc0);
  MIN = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

/* Update Second (0 - 59) */
void update_sec(void) {
  int tsec;

j:
  tsec = 0;
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("enter_sec_0-59");
  i = 3;
  lcd_cmd(0xc0);
  SEC = 0;

  while (i) {
    k = find_key();

    if (k == '*') {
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

  if (tsec >= 60) {
    tsec = 0;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("enter valid SEC");
    delay_s(2);
    goto j;
  }

  SEC = tsec;

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("SEC updated");
  lcd_cmd(0xc0);
  lcd_data((unsigned char)((SEC / 10) + 48));
  lcd_data((unsigned char)((SEC % 10) + 48));
  delay_s(2);
}

/*----------------------------------------------------------------------------
 * Display Current Time, Day and Date on 16x2 LCD
 *----------------------------------------------------------------------------*/
void print(void) {
  /* Line 1: HH:MM:SS and Day */
  lcd_cmd(0x80);
  lcd_data((unsigned char)((HOUR / 10) + 48));
  lcd_data((unsigned char)((HOUR % 10) + 48));
  lcd_data(':');
  lcd_data((unsigned char)((MIN / 10) + 48));
  lcd_data((unsigned char)((MIN % 10) + 48));
  lcd_data(':');
  lcd_data((unsigned char)((SEC / 10) + 48));
  lcd_data((unsigned char)((SEC % 10) + 48));

  lcd_cmd(0x89);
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
  delay_s(1);
}

/*----------------------------------------------------------------------------
 * Admin Mode Menu (Password Protected)
 *----------------------------------------------------------------------------*/
void menu(void) {
  char ch;
  int cnt = 0;
  int temp = 0, l_cnt;

  i = 5;

  UART0_TXByte("\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("               ADMIN REQU                 \r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("ADMIN_MODE");

a:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("ADMIN_ENT_PASS");
  lcd_cmd(0xc0);
  delay_ms(2);

  while (i) {
    k = find_key();

    if (k == '*') {
      if (i < 5) {
        temp = temp / 10;
        i++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("ADMIN_ENT_PASS");
        lcd_cmd(0xc0);
        l_cnt = temp;
        while (l_cnt) {
          lcd_data('*');
          l_cnt /= 10;
        }
      }
      continue;
    }

    if (k == '#') {
      break;
    }

    if (k >= '0' && k <= '9') {
      lcd_data('*');
      temp = (temp * 10) + (k - '0');
      i--;
    }
  }

  if (temp == pass) {
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("ENTER ADMIN MODE\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("old\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    send_time_date();
    UART0_TXByte("------------------------------------------\r\n");

    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("correct_pass");
    cnt = 0;
    delay_s(1);
  } else {
    /* Password failed */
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
      send_time_date();
      UART0_TXByte("AUTHENTICATION FAIL\r\n");
      UART0_TXByte("------------------------------------------\r\n");
    }

    delay_s(1);
    i = 5;
    goto a;
  }

  /* Admin Options Loop */
  while (1) {
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("1=rtc 2=day 3=ex");
    lcd_cmd(0xc0);
    lcd_str("4=date 5=time");
    ch = find_key();

    switch (ch) {
    case '1':
      update_RTC();
      break;

    case '2':
      update_day();
      break;

    case '3':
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
      update_dates();
      break;

    case '5':
      update_time();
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
