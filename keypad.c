/**
 *     keypad.c
 *    4x4 Matrix Keypad driver using Port 1 GPIO scanning and debouncing.
 *
 * Pin mapping:
 *   Rows R0-R3 -> P1.16 - P1.19 (GPIO outputs, driven LOW one at a time)
 *   Cols C0-C3 -> P1.20 - P1.23 (GPIO inputs, active-low with 20 ms debounce)
 */

#include "smart_gate.h"

/* 4x4 Matrix Keypad Lookup Table indexed by [row][col] */
char key[4][4] = {{'1', '2', '3', 'A'},
                  {'4', '5', '6', 'B'},
                  {'7', '8', '9', 'C'},
                  {'*', '0', '#', 'D'}};

/**
 *  Configures P1.16-P1.19 as row outputs and P1.20-P1.23 as col inputs.
 */
void keypad_int(void) {
  /* Configure P1.16-P1.25 as standard GPIO pins in PINSEL2 */
  PINSEL2 &= ~(0xFFFF << 0);

  /* Set row pins P1.16-P1.19 as outputs (1) */
  IODIR1 |= (0xF << 16);

  /* Set column pins P1.20-P1.23 as inputs (0) */
  IODIR1 &= ~(0xF << 20);
}

/**
 *   Blocking keypad scan: continuously scans rows until a key is
 *         pressed, debounced, and released, then returns its ASCII character.
 *  Pressed character from key[4][4].
 */
char find_key(void) {
  int i; /* Row pin number (16..19) */
  int j; /* Column pin number (20..23), or 0 if no column is active */

  while (1) {
    j = 0;
    IOSET1 = (0xF << 16); /* Drive all 4 rows HIGH (idle state)       */

    /* Pull one row LOW at a time and test all 4 columns */
    for (i = 16; i < 20; i++) {
      IOSET1 = (0xF << 16); /* Reset all rows HIGH                      */
      IOCLR1 = (1 << i);    /* Pull active row i LOW                    */
      delay_us(20);         /* Allow signal lines to settle             */

      j = check_col(); /* Check if any column is pulled LOW        */
      if (j) {         /* Active key detected at (row i, col j)    */
        break;
      }
    }

    /* Validate row/col indices, wait for key release, and return mapped char */
    if ((i >= 16 && i <= 19) && (j >= 20 && j <= 23)) {
      while (((IOPIN1 >> j) & 1) == 0)
        ;                         /* Block until key is released              */
      return key[i - 16][j - 20]; /* Map pin indices to 0-3 lookup indices    */
    }
  }
}

/**
 *  Scans column inputs P1.20-P1.23 with a 20 ms software debounce.
 * Active column pin number (20, 21, 22, or 23), or 0 if none pressed.
 */
int check_col(void) {
  if (((IOPIN1 >> 20) & 1) == 0) { /* Column 0 (P1.20) active-low check */
    delay_ms(20); /* 20 ms debounce delay                     */
    if (((IOPIN1 >> 20) & 1) == 0)
      return 20;
  } else if (((IOPIN1 >> 21) & 1) == 0) { /* Column 1 (P1.21) check          */
    delay_ms(20);
    if (((IOPIN1 >> 21) & 1) == 0)
      return 21;
  } else if (((IOPIN1 >> 22) & 1) == 0) { /* Column 2 (P1.22) check          */
    delay_ms(20);
    if (((IOPIN1 >> 22) & 1) == 0)
      return 22;
  } else if (((IOPIN1 >> 23) & 1) == 0) { /* Column 3 (P1.23) check          */
    delay_ms(20);
    if (((IOPIN1 >> 23) & 1) == 0)
      return 23;
  }

  return 0; /* No column active                         */
}
