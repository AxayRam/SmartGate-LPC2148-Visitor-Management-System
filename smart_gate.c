#include "smart_gate.h"

int pass1 = 2508;

int main(void) {
  int temp1 = 0, l1, p;
  int i1 = 5;
  char k1;
  int cnt1 = 0;

  /* Configure P1.24 (SW1) and P1.25 (SW2) as GPIO inputs */
  PINSEL2 &= ~(1 << 2);
  IODIR1 &= ~((1 << 24) | (1 << 25));

  /* Initialize peripherals */
  int_intrrupt();
  init_rtc();
  UART_init();
  keypad_int();
  lcd_init();

  /* Startup Banner on LCD and UART (HyperTerminal) */
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("SMART_GATE");

  UART0_TXByte("\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("               SMART GATE                 \r\n");
  UART0_TXByte("------------------------------------------\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  delay_s(1);

  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("SYSTEM ON..");

  UART0_TXByte("SYSTEM ON..\r\n");
  UART0_TXByte("------------------------------------------\r\n");
  delay_s(1);

  /* System Password Authentication */
a:
  lcd_cmd(0x01);
  lcd_cmd(0x80);
  lcd_str("SYS_ENT_PASS");
  lcd_cmd(0xc0);
  delay_ms(2);

  while (i1) {
    k1 = find_key();

    if (k1 == '*') {
      if (i1 < 5) {
        temp1 = temp1 / 10;
        i1++;
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("SYS_ENT_PASS");
        lcd_cmd(0xc0);
        l1 = temp1;
        while (l1) {
          lcd_data('*');
          l1 /= 10;
        }
      }
      continue;
    }

    if (k1 == '#') {
      break;
    }

    if (k1 >= '0' && k1 <= '9') {
      lcd_data('*');
      temp1 = (temp1 * 10) + (k1 - '0');
      i1--;
    }
  }

  if (temp1 == pass1) {
    UART0_TXByte("\r\n");
    UART0_TXByte("------------------------------------------\r\n");
    send_time_date();
    UART0_TXByte("------------------------------------------\r\n");
    UART0_TXByte("USER MODE\r\n");
    UART0_TXByte("------------------------------------------\r\n\r\n");

    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("correct_pass");
    cnt1 = 0;
    delay_s(1);
  } else {
    temp1 = 0;
    cnt1++;
    lcd_cmd(0x01);
    lcd_cmd(0x80);
    lcd_str("wrong_pass");
    lcd_data((unsigned char)(cnt1 + 48));
    lcd_str("times");

    if (cnt1 == 3) {
      p = 30;
      UART0_TXByte("\r\n------------------------------------------\r\n");
      UART0_TXByte("SYSTEM LOCK 30s\r\n");
      UART0_TXByte("------------------------------------------\r\n");

      while (p) {
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        lcd_str("SYSTEM LOCK ");
        lcd_int_num(p);
        lcd_str("s.");
        delay_s(1);
        p--;
      }
    }

    delay_s(1);
    i1 = 5;
    goto a;
  }

  /* Main User Mode Loop */
  while (1) {
    lcd_cmd(0x01);
    print();

    /* SW1 (P1.24) -> Entry Mode */
    if ((IOPIN1 & (1 << 24)) == 0) {
      delay_ms(10); /* Debounce */
      if ((IOPIN1 & (1 << 24)) == 0) {
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        entry_mode();
        while ((IOPIN1 & (1 << 24)) == 0)
          ; /* Wait for release */
      }
    }

    /* SW2 (P1.25) -> Exit Mode */
    if ((IOPIN1 & (1 << 25)) == 0) {
      delay_ms(10); /* Debounce */
      if ((IOPIN1 & (1 << 25)) == 0) {
        lcd_cmd(0x01);
        lcd_cmd(0x80);
        exit_mode();
        while ((IOPIN1 & (1 << 25)) == 0)
          ; /* Wait for release */
      }
    }
  }
}
