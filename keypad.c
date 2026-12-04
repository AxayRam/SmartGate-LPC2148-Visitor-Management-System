#include "smart_gate.h"

/* 4x4 Matrix Keypad Keymap */
char key[4][4] = {{'1', '2', '3', 'A'},
                  {'4', '5', '6', 'B'},
                  {'7', '8', '9', 'C'},
                  {'*', '0', '#', 'D'}};

/* Initialize keypad GPIO pins (Rows: P1.16-P1.19 out, Cols: P1.20-P1.23 in) */
void keypad_int(void) {
  /* Configure P1.16-P1.25 as GPIO */
  PINSEL2 &= ~(0xFFFF << 0);

  /* Set rows P1.16-P1.19 as output */
  IODIR1 |= (0xF << 16);

  /* Set columns P1.20-P1.23 as input */
  IODIR1 &= ~(0xF << 20);
}

/* Scan keypad and return pressed character (blocking with release wait) */
char find_key(void) {
  int i, j;

  while (1) {
    j = 0;
    IOSET1 = (0xF << 16); /* All rows HIGH */

    for (i = 16; i < 20; i++) {
      IOSET1 = (0xF << 16); /* Drive all rows HIGH */
      IOCLR1 = (1 << i);    /* Pull current row LOW */
      delay_us(20);

      j = check_col();
      if (j) {
        break;
      }
    }

    if ((i >= 16 && i <= 19) && (j >= 20 && j <= 23)) {
      /* Wait until key is released */
      while (((IOPIN1 >> j) & 1) == 0)
        ;
      return key[i - 16][j - 20];
    }
  }
}

/* Check active column with 20 ms debounce; returns column pin (20-23) or 0 */
int check_col(void) {
  if (((IOPIN1 >> 20) & 1) == 0) {
    delay_ms(20);
    if (((IOPIN1 >> 20) & 1) == 0)
      return 20;
  } else if (((IOPIN1 >> 21) & 1) == 0) {
    delay_ms(20);
    if (((IOPIN1 >> 21) & 1) == 0)
      return 21;
  } else if (((IOPIN1 >> 22) & 1) == 0) {
    delay_ms(20);
    if (((IOPIN1 >> 22) & 1) == 0)
      return 22;
  } else if (((IOPIN1 >> 23) & 1) == 0) {
    delay_ms(20);
    if (((IOPIN1 >> 23) & 1) == 0)
      return 23;
  }

  return 0;
}
