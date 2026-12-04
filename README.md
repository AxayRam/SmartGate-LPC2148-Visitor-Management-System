# SmartGate-LPC2148-Visitor-Management-System

Register-level Embedded C firmware for an LPC2148 (ARM7TDMI-S) authorized
visitor-management system. The firmware supports a 4x4 keypad, a 16x2 LCD,
on-chip RTC timestamps and stay-duration tracking, UART0 audit logs, and
password-protected RTC configuration through EINT1.

## Hardware connections

| Peripheral | LPC2148 pins |
| --- | --- |
| UART0 TXD/RXD | P0.0 / P0.1 |
| Keypad rows | P0.4–P0.7 |
| Keypad columns (with pull-ups) | P0.8–P0.11 |
| EINT1 clock-configuration button | P0.14 |
| LCD D0–D7 | P1.16–P1.23 |
| LCD RS / Enable | P1.24 / P1.25 |

Use an 8-bit LCD interface and a 4x4 keypad with the conventional
`1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D` layout. Connect the EINT1 button
to produce a rising edge and provide an appropriate external pull-down.

## Build and operation

Create an LPC2148 target in Keil uVision, add `SmartGate.c`, and build it with
the ARM compiler and the LPC2148 device startup/system configuration. Configure
the peripheral clock (PCLK) to 15 MHz; UART0 is initialized for approximately
9600 baud, and the RTC prescaler is set for that PCLK. The firmware uses direct
register access and does not require an external driver library.

Enter a four-digit ID followed by `#` to record an entry. Enter the same ID
again to record its exit; `*` clears the current entry. The demonstration
authorization list is `1001`, `2002`, `3141`, and `4242`. UART0 outputs entry,
exit, denied-ID, timestamp, and stay-duration audit records.

Press the EINT1 button, then enter the four-digit RTC configuration PIN
(`7391`). On success, enter the new date and time as `YYMMDDHHMM`. The initial
clock value is set to 1 January 2026 if the RTC date registers are unset.

The authorization list and RTC PIN are demonstration values compiled into the
firmware. Replace them and add suitable physical and software security controls
before deploying a real access-control system. Verify LCD timing and keypad
pull-ups against the specific board before use.
