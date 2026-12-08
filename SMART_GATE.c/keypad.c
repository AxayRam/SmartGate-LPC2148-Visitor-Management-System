/**
 * @file    keypad.c
 * @brief   4x4 Matrix Keypad driver using Port 1 GPIO scanning and debouncing.
 */

#include "smart_gate.h" /* Include master SmartGate definitions & SFRs  */

/* 4x4 Matrix Keypad Lookup Table indexed by [row (0..3)][col (0..3)] */
char key[4][4] = {
    {'1', '2', '3', 'A'},  /* Row 0 keys: P1.16 (Cols P1.20..P1.23)        */
    {'4', '5', '6', 'B'},  /* Row 1 keys: P1.17 (Cols P1.20..P1.23)        */
    {'7', '8', '9', 'C'},  /* Row 2 keys: P1.18 (Cols P1.20..P1.23)        */
    {'*', '0', '#', 'D'}}; /* Row 3 keys: P1.19 (Cols P1.20..P1.23)        */

/**
 * @brief Configures P1.16-P1.19 as row outputs and P1.20-P1.23 as col inputs.
 */
void keypad_int(void) {      /* Begin keypad GPIO initialization function    */
  PINSEL2 &= ~(0xFFFF << 0); /* Configure P1.16-P1.25 as standard GPIO pins  */

  IODIR1 |= (0xF << 16); /* Set row pins P1.16-P1.19 as outputs (1)      */

  IODIR1 &= ~(0xF << 20); /* Set column pins P1.20-P1.23 as inputs (0)    */
} /* End of keypad_int()                          */

/**
 * @brief  Blocking keypad scan: returns pressed ASCII character after release.
 * @return Pressed character from key[4][4].
 */
char find_key(void) { /* Begin blocking keypad scan function          */
  int i;              /* Row pin index variable (16..19)              */
  int j;              /* Column pin index variable (20..23), or 0     */

  while (1) {             /* Loop continuously until a valid key pressed  */
    j = 0;                /* Reset detected column pin to 0 (none)        */
    IOSET1 = (0xF << 16); /* Drive all 4 row pins HIGH (inactive state)   */

    for (i = 16; i < 20; i++) { /* Iterate through row pins P1.16 to P1.19 */
      IOSET1 = (0xF << 16); /* Set all 4 rows HIGH before pulling one LOW   */
      IOCLR1 = (1 << i);    /* Pull current row pin i LOW to scan it        */
      delay_us(20);         /* Wait 20 us for row/column lines to settle    */

      j = check_col(); /* Scan columns P1.20-P1.23 for active-low key  */
      if (j) {         /* If a column returned non-zero (key pressed)  */
        break;         /* Exit row scan loop with row i and col j      */
      } /* End column detected check                    */
    } /* End row scanning loop                        */

    if ((i >= 16 && i <= 19) &&
        (j >= 20 && j <= 23)) { /* Verify valid row/col bounds  */
      while (((IOPIN1 >> j) & 1) ==
             0) /* Wait while key remains pressed (col == 0)    */
        ;       /* Empty wait loop until key is released        */
      return key[i - 16][j - 20]; /* Return ASCII character from lookup table */
    } /* End valid key check                          */
  } /* Repeat scan if no key was pressed            */
} /* End of find_key()                            */

/**
 * @brief  Scans column inputs P1.20-P1.23 with a 20 ms software debounce.
 * @return Active column pin number (20, 21, 22, or 23), or 0 if none pressed.
 */
int check_col(void) { /* Begin column scanning & debounce function    */
  if (((IOPIN1 >> 20) & 1) == 0) { /* Check if Column 0 (P1.20) is LOW */
    delay_ms(20); /* Wait 20 ms to filter mechanical key bounce   */
    if (((IOPIN1 >> 20) & 1) == 0) /* Re-verify Column 0 (P1.20) is still LOW */
      return 20; /* Return pin number 20 for Column 0            */
  } else if (((IOPIN1 >> 21) & 1) ==
             0) { /* Else check if Column 1 (P1.21) is LOW        */
    delay_ms(20); /* Wait 20 ms for switch debounce               */
    if (((IOPIN1 >> 21) & 1) == 0) /* Re-verify Column 1 (P1.21) is still LOW */
      return 21; /* Return pin number 21 for Column 1            */
  } else if (((IOPIN1 >> 22) & 1) ==
             0) { /* Else check if Column 2 (P1.22) is LOW        */
    delay_ms(20); /* Wait 20 ms for switch debounce               */
    if (((IOPIN1 >> 22) & 1) == 0) /* Re-verify Column 2 (P1.22) is still LOW */
      return 22; /* Return pin number 22 for Column 2            */
  } else if (((IOPIN1 >> 23) & 1) ==
             0) { /* Else check if Column 3 (P1.23) is LOW        */
    delay_ms(20); /* Wait 20 ms for switch debounce               */
    if (((IOPIN1 >> 23) & 1) == 0) /* Re-verify Column 3 (P1.23) is still LOW */
      return 23; /* Return pin number 23 for Column 3            */
  } /* End column checks                            */

  return 0; /* Return 0 if no column key is active          */
} /* End of check_col()                           */
