#include "smart_gate.h"

/* Authorized ID List */
char ID_ARRAY[][7] = {"A26BC0", "A26BC1", "A26BC2", "A26BC3", "A26BC4",
                      "A26BC5", "A26BC6", "A26BC7", "A26BC8", "A26BC9"};
#define ID_COUNT (sizeof(ID_ARRAY) / sizeof(ID_ARRAY[0]))

int l = 0;    /* Count of members currently inside */
old1 old[10]; /* Active inside member records */

/* Send current TIME, DATE, and DAY to UART0 (HyperTerminal) */
void send_time_date(void) {
  UART0_TXByte("TIME:");
  UART0_Char((char)((HOUR / 10) + 48));
  UART0_Char((char)((HOUR % 10) + 48));
  UART0_Char(':');
  UART0_Char((char)((MIN / 10) + 48));
  UART0_Char((char)((MIN % 10) + 48));
  UART0_Char(':');
  UART0_Char((char)((SEC / 10) + 48));
  UART0_Char((char)((SEC % 10) + 48));
  UART0_TXByte("\r\n");

  UART0_TXByte("DATE:");
  UART0_Char((char)((DOM / 10) + 48));
  UART0_Char((char)((DOM % 10) + 48));
  UART0_Char('/');
  UART0_Char((char)((MONTH / 10) + 48));
  UART0_Char((char)((MONTH % 10) + 48));
  UART0_Char('/');
  UART0_Char((char)((YEAR / 1000) + 48));
  UART0_Char((char)(((YEAR / 100) % 10) + 48));
  UART0_Char((char)(((YEAR / 10) % 10) + 48));
  UART0_Char((char)((YEAR % 10) + 48));
  UART0_TXByte("\r\n");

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

/* Handle Member Entry */
void entry_mode(void) {
  char str[7], key1;
  int h, j;
  int i, found = -1;
  int already_inside = 0;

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

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("Enter_ID:A00BC0");
  lcd_cmd(0xc0);

  /* Read 6-character ID with '*' backspace */
  i = 0;
  while (i < 6) {
    key1 = find_key();

    if (key1 == '*') {
      if (i > 0) {
        i--;
        str[i] = '\0';
        lcd_cmd(0x01);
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

    str[i] = key1;
    lcd_data((unsigned char)str[i]);
    i++;
  }
  str[6] = '\0';

  /* Verify ID in authorized list and check if already inside */
  for (i = 0; i < (int)ID_COUNT; i++) {
    if (strcmp(ID_ARRAY[i], str) == 0) {
      for (j = 0; j < l; j++) {
        if (strcmp(old[j].ID, str) == 0) {
          already_inside = 1;
          break;
        }
      }
      if (!already_inside) {
        found = i;
      }
      break;
    }
  }

  if (found >= 0) {
    /* Save entry record */
    strcpy(old[l].ID, ID_ARRAY[found]);
    old[l].odate = DOM;
    old[l].omonth = MONTH;
    old[l].oyear = YEAR;
    old[l].osec = SEC;
    old[l].omin = MIN;
    old[l].ohour = HOUR;
    l++;

    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("SUCCESS..");
    lcd_cmd(0xC0);
    lcd_str("ENTRY_CONFIRM");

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
    UART0_Char((char)((l / 10) + 48));
    UART0_Char((char)((l % 10) + 48));
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");
  } else if (already_inside) {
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

  delay_s(1);
}
