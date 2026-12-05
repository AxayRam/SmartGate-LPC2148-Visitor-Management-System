<div align="center">

# SmartGate

### Authorized Visitor Management System with Password-Protected RTC Configuration

![MCU](https://img.shields.io/badge/MCU-NXP%20LPC2148%20(ARM7TDMI--S)-blue.svg)
![Language](https://img.shields.io/badge/Language-Embedded%20C%20(Register--Level)-brightgreen.svg)
![IDE](https://img.shields.io/badge/IDE-Keil%20%C2%B5Vision-orange.svg)
![Peripherals](https://img.shields.io/badge/Peripherals-LCD%20%7C%20Keypad%20%7C%20RTC%20%7C%20UART0%20%7C%20EINT1-purple.svg)
![Status](https://img.shields.io/badge/Status-Tested%20on%20Hardware-success.svg)

**A standalone ARM7 (LPC2148) access-control system that validates visitors, tracks live occupancy, measures stay duration, and keeps a timestamped audit log, with an interrupt-driven, password-protected admin mode for RTC configuration.**

</div>

---

## 📑 Table of Contents

| # | Section | Description |
| :---: | :--- | :--- |
| **01** | [Project Overview](#1-project-overview) | Introduction, objectives and system functionality |
| **02** | [Key Features](#2-key-features) | Main features and system capabilities |
| **03** | [Hardware Setup](#3-hardware-setup) | Development board and hardware components |
| **04** | [System Architecture](#4-system-architecture) | Hardware block diagram and firmware architecture |
| **05** | [Pin Connections](#5-pin-connections) | Pin mapping, Proteus schematic and clock configuration |
| **06** | [System Workflow](#6-system-workflow) | Complete flowchart and operational logic |
| **07** | [Step-by-Step Operation](#7-step-by-step-operation) | System operation with LCD demonstrations |
| **08** | [Keypad Layout and Demo Credentials](#8-keypad-layout-and-demo-credentials) | Keypad pin mapping diagram, passwords and authorized IDs |
| **09** | [UART0 Audit Log](#9-uart0-audit-log) | Serial communication and event logging |
| **10** | [Test Results](#10-test-results) | Functional testing and validation results |
| **11** | [Repository Structure](#11-repository-structure) | Source files, modules and project organization |
| **12** | [Build and Flash Guide](#12-build-and-flash-guide) | Keil µVision compilation and Flash Magic programming |
| **13** | [Limitations and Future Scope](#13-limitations-and-future-scope) | Current limitations and future improvements |
| **14** | [Documentation](#14-documentation) | Project report and technical references |
| **15** | [Author and License](#15-author-and-license) | Author information and licensing |

---

## 1. Project Overview

**SmartGate** runs on the **NXP LPC2148 (ARM7TDMI-S)** microcontroller and is written in register-level Embedded C. It controls gate access for a fixed list of authorized visitors, tracks who is currently inside, calculates how long each visitor stayed, and prints every event with a timestamp to a PC serial terminal.

The system is operated with a **4x4 matrix keypad**, three push buttons and a **16x2 LCD**. The Real-Time Clock (RTC) can only be changed from a separate **Admin Mode**, which is triggered by a hardware interrupt (`EINT1`) and protected by a password.

### Objectives

- **Password-gated boot:** a 4-digit startup password is required before User Mode opens, with a 30-second lockout after 3 consecutive wrong attempts.
- **Visitor validation:** accept 6-character alphanumeric Visitor IDs from the keypad and reject any ID that is not authorized.
- **Entry and exit tracking:** register entries and exits with dedicated switches, and block duplicate entries, unknown exits and over-capacity entries.
- **Duration calculation:** timestamp each transaction from the on-chip RTC and compute the stay duration (`HH:MM:SS`), including midnight rollover.
- **Interrupt-driven admin mode:** enter Admin Mode through `EINT1`, authenticate with a password, then edit the RTC date, weekday and time with leap-year-aware validation.
- **Dual monitoring:** show prompts, clock and status on the LCD while sending complete logs over UART0.

---

## 2. Key Features

| Feature | Description |
| :--- | :--- |
| **Boot password** | 4-digit password, 30 s lockout after 3 failures |
| **Authorized ID list** | 10 IDs (`A26BC0` to `A26BC9`) stored in Flash |
| **Entry control** | Valid ID check, duplicate detection, `GATE FULL` at 10 visitors |
| **Exit control** | Searches active visitors, removes the record, calculates duration |
| **Live clock** | Time, weekday and date on the LCD in idle mode |
| **Admin mode** | `EINT1` interrupt, password protected, 3-attempt limit |
| **RTC editing** | Year, month, day, weekday, hour, minute, second with leap-year validation |
| **Audit trail** | Timestamped UART0 log at 9600 baud, 8N1 |
| **Input handling** | Software debounce on keypad (20 ms) and switches (10 ms), `*` as backspace |

---

## 3. Hardware Setup

Implemented and tested on a **Vector India ARM7 (LPC2148) Advanced Development Board, Series 1.1**, using the onboard 16x2 LCD (JHD 162A), an external 4x4 membrane keypad, active-low push buttons, the onboard 32.768 kHz RTC crystal, and the DB9 RS-232 (`ADM232` / `MAX232`) UART0 interface.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/01-hardware-setup-top-view.jpeg" alt="SmartGate LPC2148 full hardware setup, top view" width="420" />
      <br />
      <b>Full Hardware Setup (Top View)</b><br />
      <sub>LPC2148 board, 16x2 LCD, 4x4 keypad, push buttons, USB power and UART0 DB9</sub>
    </td>
    <td align="center">
      <img src="images/02-hardware-wiring-overview.jpeg" alt="SmartGate LPC2148 peripheral wiring overview" width="320" />
      <br />
      <b>Peripheral and Jumper Wiring</b><br />
      <sub>Port 0 (LCD, UART, EINT1) and Port 1 (keypad, switches)</sub>
    </td>
  </tr>
</table>
</div>

> **Note:** `SW1`, `SW2` and `SW3` are the logical switch names used in the firmware and this document. They are wired to pins `P1.24`, `P1.25` and `P0.14` respectively, and may not match the silkscreen labels printed on the development board.

---

## 4. System Architecture

<div align="center">
  <img src="images/13-system-architecture-diagram.jpeg" alt="Visitor Access Control System NXP LPC2148 Architecture Diagram" width="760" />
  <br />
  <b>Visitor Access Control System Architecture (NXP LPC2148)</b><br />
  <sub>User inputs (4x4 keypad, SW1, SW2, SW3 EINT1), LPC2148 core subsystems (Flash, RTC, VIC, RAM) and LCD/UART0 outputs</sub>
</div>

<br />

```mermaid
flowchart LR
    subgraph Inputs["User and Control Inputs"]
        KP["4x4 Matrix Keypad<br/>P1.16-P1.19 Rows, P1.20-P1.23 Cols<br/>ID, password and RTC input"]
        SW1["SW1 Entry Switch<br/>P1.24 active-low"]
        SW2["SW2 Exit Switch<br/>P1.25 active-low"]
        SW3["SW3 Admin Interrupt<br/>P0.14 / EINT1 falling edge"]
    end

    subgraph MCU["NXP LPC2148 - ARM7TDMI-S - CCLK 60 MHz, PCLK 15 MHz"]
        FLASH["Flash Memory<br/>Authorized IDs A26BC0-A26BC9<br/>System and admin passwords"]
        VIC["VIC and EINT1 ISR<br/>Channel 15, Slot 0"]
        RTC["On-chip RTC<br/>32.768 kHz crystal"]
        LOGIC["Core Firmware Logic<br/>Validation, duration, leap-year check"]
        RAM["RAM Visitor Records<br/>old[10] and occupancy count l"]
    end

    subgraph Outputs["Local and PC Outputs"]
        LCD["16x2 LCD JHD 162A<br/>D0-D7: P0.16-P0.23, RS: P0.8, EN: P0.9"]
        UART["UART0 to MAX232 to PC Terminal<br/>TXD0 P0.0, RXD0 P0.1, 9600 8N1"]
    end

    KP --> LOGIC
    SW1 --> LOGIC
    SW2 --> LOGIC
    SW3 --> VIC --> LOGIC
    FLASH --> LOGIC
    RTC --> LOGIC
    LOGIC <--> RAM
    LOGIC --> LCD
    LOGIC --> UART
```

---

## 5. Pin Connections

### Proteus Simulation Schematic

<div align="center">
  <img src="images/11-proteus-simulation-schematic.png" alt="SmartGate Proteus simulation schematic" width="680" />
  <br />
  <b>Proteus Circuit Schematic (ARM7 / LPC21xx simulation)</b><br />
  <sub>LM016L LCD (data P0.16-P0.23, RS = P0.8, EN = P0.9), 4x4 keypad (P1.16-P1.23), SW1/SW2 (P1.24/P1.25), SW3 on EINT1 with 10k pull-up (P0.14), UART0 through COMPIM and virtual terminal (P0.0/P0.1)</sub>
</div>

### LPC2148 Pinout

```text
                       +-----------------------------------+
                       |           NXP LPC2148             |
                       |           (ARM7TDMI-S)            |
                       |                                   |
  UART0 TXD0 --------> | P0.0                       P1.16  | -----> Keypad Row 0 (R0)
  UART0 RXD0 <-------- | P0.1                       P1.17  | -----> Keypad Row 1 (R1)
                       |                            P1.18  | -----> Keypad Row 2 (R2)
  LCD RS ------------> | P0.8                       P1.19  | -----> Keypad Row 3 (R3)
  LCD EN ------------> | P0.9                       P1.20  | <----- Keypad Col 0 (C0)
  (LCD RW -> GND)      |                            P1.21  | <----- Keypad Col 1 (C1)
                       |                            P1.22  | <----- Keypad Col 2 (C2)
  SW3 (Admin EINT1) -> | P0.14 (EINT1 / VIC Ch.15)  P1.23  | <----- Keypad Col 3 (C3)
                       |                            P1.24  | <----- SW1 (Entry Switch)
  LCD D0 - D7 -------> | P0.16 - P0.23 (8-bit bus)  P1.25  | <----- SW2 (Exit Switch)
                       |                                   |
  32.768 kHz XTAL ---> | RTCX1 / RTCX2 (on-chip RTC)       |
  12 MHz XTAL -------> | XTAL1 / XTAL2 (CCLK 60 MHz)       |
                       +-----------------------------------+
```

### Pin Configuration Table

| Peripheral / Signal | LPC2148 Pin(s) | Direction / Function | Configuration Details | Source File |
| :--- | :--- | :--- | :--- | :--- |
| **LCD data D0-D7** | `P0.16` - `P0.23` | GPIO output | 8-bit parallel data bus | `lcd_init.c` |
| **LCD RS / EN** | `P0.8` (RS), `P0.9` (EN) | GPIO output | Control pins, RW tied to GND (write only) | `lcd_init.c` |
| **Keypad rows R0-R3** | `P1.16` - `P1.19` | GPIO output | Active-low row scanning | `keypad.c` |
| **Keypad columns C0-C3** | `P1.20` - `P1.23` | GPIO input | Column read with 20 ms debounce | `keypad.c` |
| **SW1 (visitor entry)** | `P1.24` | GPIO input | Active-low, 10 ms debounce | `smart_gate.c` |
| **SW2 (visitor exit)** | `P1.25` | GPIO input | Active-low, 10 ms debounce | `smart_gate.c` |
| **SW3 (admin interrupt)** | `P0.14` (`EINT1`) | External interrupt | Falling edge, VIC channel 15, slot 0 (`0x2F`) | `intrupt_inti.c` |
| **UART0 TXD0 / RXD0** | `P0.0` / `P0.1` | Serial UART | 9600 baud, 8 data bits, no parity, 1 stop bit | `uart.c` |
| **RTC clock** | `RTCX1` / `RTCX2` | On-chip RTC | External 32.768 kHz crystal (`CCR = 0x11`) | `rtc_init.c` |

### Clock and Prescaler Settings (`smart_gate.h`)

| Item | Value |
| :--- | :--- |
| Crystal (`CCLK` macro) | 12 MHz |
| PLL clock | 12 MHz x 5 = 60 MHz |
| Peripheral clock (`PCLK`) | 60 MHz / 4 = 15 MHz |
| UART0 divisor | 15,000,000 / (16 x 9600) = 97 |

---

## 6. System Workflow

<div align="center">
  <img src="images/14-system-flowchart-diagram.jpeg" alt="SmartGate Complete System Flowchart Diagram" width="660" />
  <br />
  <b>SmartGate System Flowchart</b><br />
  <sub>End-to-end execution flow across Boot Authentication, Idle Loop, Entry Mode, Exit Mode and Admin RTC Mode</sub>
</div>

<br />

```mermaid
flowchart TD
    START(["Power on / Reset"]) --> INIT["Initialize EINT1/VIC, RTC, UART0, Keypad, LCD"]
    INIT --> BANNER["LCD: SMART_GATE and SYSTEM ON<br/>Boot banner sent on UART0"]
    BANNER --> SYSPASS["Prompt SYS_ENT_PASS<br/>Read 4-digit password"]

    SYSPASS --> CHK_SYS{"Password correct?"}
    CHK_SYS -- "No, fewer than 3 tries" --> WRONG_SYS["Display wrong_pass"] --> SYSPASS
    CHK_SYS -- "No, 3 tries used" --> LOCK30["Lock system for 30 s<br/>Log SYSTEM LOCK on UART0"] --> SYSPASS
    CHK_SYS -- "Yes" --> IDLE["Main loop: live RTC on LCD<br/>HH:MM:SS DAY and DD/MM/YYYY"]

    IDLE --> POLL_SW{"Which input?"}

    POLL_SW -- "SW1 P1.24" --> ENT_CAP{"Gate full?<br/>10 inside"}
    ENT_CAP -- "Yes" --> ENT_FULL["LCD and UART: GATE FULL"] --> IDLE
    ENT_CAP -- "No" --> ENT_ID["Read 6-char ID<br/>Enter_ID prompt"]
    ENT_ID --> ENT_VAL{"ID check"}
    ENT_VAL -- "Valid and outside" --> ENT_OK["Save timestamp in old[l], l++<br/>LCD: ENTRY_CONFIRM, UART log"] --> IDLE
    ENT_VAL -- "Already inside" --> ENT_DUP["LCD: ALREADY INSIDE, UART log"] --> IDLE
    ENT_VAL -- "Unknown ID" --> ENT_INV["LCD: INVALID ID, UART log"] --> IDLE

    POLL_SW -- "SW2 P1.25" --> EXT_EMP{"Anyone inside?"}
    EXT_EMP -- "No" --> EXT_NONE["LCD: NO MEMBER INSIDE"] --> IDLE
    EXT_EMP -- "Yes" --> EXT_ID["Read 6-char ID<br/>EXIT_ID prompt"]
    EXT_ID --> EXT_FND{"Found in old array?"}
    EXT_FND -- "Yes" --> EXT_OK["Compute duration HH:MM:SS<br/>Remove record, l--<br/>LCD: EXIT_CONFIRM, UART log"] --> IDLE
    EXT_FND -- "No" --> EXT_NO["LCD: NO_ENTRY_AVAIL, UART log"] --> IDLE

    POLL_SW -- "SW3 EINT1 P0.14" --> ADM_PASS["Log ADMIN REQU<br/>Prompt ADMIN_ENT_PASS"]
    ADM_PASS --> CHK_ADM{"Admin password correct?"}
    CHK_ADM -- "No, fewer than 3 tries" --> ADM_WRG["Display wrong_pass"] --> ADM_PASS
    CHK_ADM -- "No, 3 tries used" --> ADM_FAIL["Display auth fail<br/>Log AUTHENTICATION FAIL"] --> IDLE
    CHK_ADM -- "Yes" --> ADM_MENU["Log old RTC<br/>Menu: 1 rtc, 2 day, 3 exit, 4 date, 5 time"]
    ADM_MENU -- "1, 2, 4, 5" --> ADM_UPD["Update and validate<br/>leap-year aware"] --> ADM_MENU
    ADM_MENU -- "3 Exit" --> ADM_EXIT["Log new RTC on UART0<br/>Return from ISR"] --> IDLE
```

---

## 7. Step-by-Step Operation

### Phase 1: Startup and Idle Clock

1. On power-up, `main()` initializes `EINT1`, RTC, UART0, keypad and LCD, then shows `SMART_GATE` and `SYSTEM ON..`.
2. After the startup password is entered, the main loop continuously refreshes the live time, weekday and date on the LCD.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/03-lcd-startup-banner.jpeg" alt="LCD startup banner SMART_GATE" width="360" />
      <br />
      <b>1. System Startup Banner</b><br />
      <sub>LCD shows <code>SMART_GATE</code> on initialization</sub>
    </td>
    <td align="center">
      <img src="images/04-lcd-rtc-idle-display.jpeg" alt="LCD live RTC idle display" width="360" />
      <br />
      <b>2. Idle RTC Display</b><br />
      <sub>Live time, weekday and date on the LCD</sub>
    </td>
  </tr>
</table>
</div>

---

### Phase 2: Visitor Entry and Exit (`SW1` / `SW2`)

**Entry (`SW1`, `P1.24`)**

- Prompts `Enter_ID:A00BC0`. The visitor types a 6-character ID; `*` works as backspace.
- A valid ID that is not already inside is timestamped into `old[l]` and `l` is incremented. The LCD shows `SUCCESS.. / ENTRY_CONFIRM` and UART0 logs the event.
- A duplicate shows `ALREADY INSIDE`, an unknown ID shows `INVALID ID`, and at full capacity the LCD shows `GATE FULL`.

**Exit (`SW2`, `P1.25`)**

- Prompts `EXIT_ID:A00BC0`. If the ID is found in `old[0..l-1]`, the stay duration is calculated in `HH:MM:SS` (midnight rollover handled by adding 86,400 s).
- The LCD shows `SUCCESS.. / EXIT_CONFIRM`, the record is removed with `memmove()`, `l` is decremented, and the exit with duration is logged on UART0.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/05-lcd-visitor-id-input.jpeg" alt="LCD visitor ID input screen" width="360" />
      <br />
      <b>3. Visitor ID Input</b><br />
      <sub>Entering a 6-character ID such as <code>A26BC...</code> on the keypad</sub>
    </td>
    <td align="center">
      <img src="images/06-lcd-entry-confirmed.jpeg" alt="LCD entry confirmed screen" width="360" />
      <br />
      <b>4. Entry Confirmed</b><br />
      <sub>Authorized ID accepted: <code>SUCCESS..</code> / <code>ENTRY_CONFIRM</code></sub>
    </td>
  </tr>
</table>
</div>

---

### Phase 3: Interrupt-Driven Admin Mode (`SW3` / `EINT1`)

1. Pressing `SW3` fires the `EINT1` interrupt service routine, which logs `ADMIN REQU` on UART0 and opens the admin menu.
2. The admin enters the admin password, shown as `*` on the LCD. After 3 wrong attempts the LCD shows `auth fail` and UART0 logs `AUTHENTICATION FAIL`.
3. On success the old RTC value is logged and the menu appears: `1=rtc 2=day 3=ex` / `4=date 5=time`.
4. Each update is validated: year (2000-2099), month (1-12), day of month (leap-year aware), weekday (0-6, 0 = SUN), hour (0-12), minute (0-59) and second (0-59). Choosing `3` logs the new RTC value and returns to normal mode.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/07-lcd-admin-password-prompt.jpeg" alt="LCD admin password prompt" width="360" />
      <br />
      <b>5. Masked Admin Password Prompt</b><br />
      <sub><code>ADMIN_ENT_PASS</code> with masked input</sub>
    </td>
    <td align="center">
      <img src="images/08-lcd-auth-success.jpeg" alt="LCD authentication success" width="360" />
      <br />
      <b>6. Authentication Verified</b><br />
      <sub><code>correct_pass</code> shown before the menu opens</sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="images/09-lcd-admin-menu.jpeg" alt="LCD admin RTC configuration menu" width="360" />
      <br />
      <b>7. Admin Configuration Menu</b><br />
      <sub><code>1=rtc 2=day 3=ex</code> / <code>4=date 5=time</code></sub>
    </td>
    <td align="center">
      <img src="images/10-lcd-admin-update-day.jpeg" alt="LCD admin update day prompt" width="360" />
      <br />
      <b>8. Updating the Weekday</b><br />
      <sub><code>enter_day_0-6</code> (0 = SUN ... 6 = SATUR)</sub>
    </td>
  </tr>
</table>
</div>

---

## 8. Keypad Layout and Demo Credentials

### 4x4 Matrix Keypad Pin Mapping (`keypad.c`)

<div align="center">
  <img src="images/12-keypad-pin-mapping.png" alt="4x4 Matrix Keypad Layout and LPC2148 Pin Mapping" width="700" />
  <br />
  <b>4x4 Matrix Keypad Layout and LPC2148 Pin Mapping</b><br />
  <sub>Rows P1.16–P1.19 (GPIO Outputs) and Columns P1.20–P1.23 (GPIO Inputs with 20 ms debounce)</sub>
</div>

<br />

| Row / Col | Col 0 (`P1.20`) | Col 1 (`P1.21`) | Col 2 (`P1.22`) | Col 3 (`P1.23`) |
| :--- | :---: | :---: | :---: | :---: |
| **Row 0 (`P1.16`)** | `1` | `2` | `3` | `A` |
| **Row 1 (`P1.17`)** | `4` | `5` | `6` | `B` |
| **Row 2 (`P1.18`)** | `7` | `8` | `9` | `C` |
| **Row 3 (`P1.19`)** | `*` (backspace) | `0` | `#` (confirm) | `D` |

### Demo Constants

| Parameter | Value | Source File |
| :--- | :--- | :--- |
| System startup password | `2508` | `smart_gate.c` (`pass1`) |
| Admin mode password | `1111` | `admin_mode.c` (`pass`) |
| Authorized visitor IDs | `A26BC0` to `A26BC9` (10 IDs) | `entry_mode.c` (`ID_ARRAY`) |
| Maximum occupancy | 10 visitors | `smart_gate.h` (`old[10]`) |
| UART0 settings | 9600 baud, 8N1 | `smart_gate.h` / `uart.c` |

> **Security note:** these credentials are hardcoded for laboratory demonstration only. Do not reuse them in a real deployment (see [Limitations and Future Scope](#13-limitations-and-future-scope)).

---

## 9. UART0 Audit Log

Connect any serial terminal (PuTTY, Tera Term, HyperTerminal) at **9600 baud, 8 data bits, no parity, 1 stop bit (8N1)**. The output below is a real capture from the hardware (`logs/LOG_file.TXT`). It shows boot, an admin RTC change (weekday corrected from `SAT` to `THU`), a failed admin login, two entries, a duplicate entry, an invalid ID, two exits with durations, and an unknown exit.

```text
------------------------------------------
------------------------------------------
               SMART GATE
------------------------------------------
------------------------------------------
SYSTEM ON..
------------------------------------------

------------------------------------------
TIME:17:43:57
DATE:03/12/2026
DAY:SAT
------------------------------------------
USER MODE
------------------------------------------
------------------------------------------
               ADMIN REQU
------------------------------------------
------------------------------------------
------------------------------------------
ENTER ADMIN MODE
------------------------------------------
old
------------------------------------------
------------------------------------------
TIME:17:45:12
DATE:03/12/2026
DAY:SAT
------------------------------------------

------------------------------------------
new
------------------------------------------
------------------------------------------
TIME:17:45:31
DATE:03/12/2026
DAY:THU
------------------------------------------

------------------------------------------
               ADMIN REQU
------------------------------------------
------------------------------------------
TIME:17:45:59
DATE:03/12/2026
DAY:THU
AUTHANTICATION FAIL
------------------------------------------

ENTRY_CONFIRM=A26BC5
------------------------------------------
ID:A26BC5
TIME:17:46:42
DATE:03/12/2026
DAY:THU
INSIDE=01
------------------------------------------

ENTRY_CONFIRM=A26BC7
------------------------------------------
ID:A26BC7
TIME:17:47:10
DATE:03/12/2026
DAY:THU
INSIDE=02
------------------------------------------

ALREADY INSIDE: A26BC7

------------------------------------------
ID:A26BCC NOT FOUND, FAILED
TIME:17:47:32
DATE:03/12/2026
DAY:THU
------------------------------------------
A26BCC
INVALID ID

EXIT DONE= A26BC7
------------------------------------------
ID:A26BC7
TIME:17:48:01
DATE:03/12/2026
DAY:THU
DURATION:00:00:51
INSIDE=01
------------------------------------------

EXIT DONE= A26BC5
------------------------------------------
ID:A26BC5
TIME:17:48:10
DATE:03/12/2026
DAY:THU
DURATION:00:01:29
INSIDE=00
------------------------------------------

NO ENTRY AVAILABLE
```

---

## 10. Test Results

All cases below were verified on the physical board. UART evidence comes from the captured log in [Section 9](#9-uart0-audit-log).

| # | Test Case | Expected Result | Result |
| :---: | :--- | :--- | :---: |
| 1 | Power-on banner | `SMART_GATE` / `SYSTEM ON..` on LCD and UART0 | Pass |
| 2 | Boot password and lockout | Correct password opens User Mode; 3 failures lock for 30 s | Pass |
| 3 | Live RTC display | Time, weekday and date refresh on the LCD | Pass |
| 4 | Authorized entry | `ENTRY_CONFIRM`, occupancy increments (`INSIDE=01`, `INSIDE=02`) | Pass |
| 5 | Duplicate entry | `ALREADY INSIDE` for the same ID | Pass |
| 6 | Unauthorized ID | `INVALID ID` for `A26BCC` | Pass |
| 7 | Authorized exit | `EXIT DONE` with duration and occupancy decrement | Pass |
| 8 | Exit of unknown ID | `NO ENTRY AVAILABLE` | Pass |
| 9 | Duration calculation | `A26BC7` stayed `00:00:51` | Pass |
| 10 | Admin entry through `EINT1` | `ADMIN REQU` logged, password prompt appears | Pass |
| 11 | Admin wrong password | `AUTHANTICATION FAIL` logged after 3 failures | Pass |
| 12 | Admin correct password | `correct_pass`, menu opens, RTC edited | Pass |
| 13 | RTC editing log | `old` and `new` RTC values printed (`SAT` changed to `THU`) | Pass |
| 14 | Midnight rollover and leap-year logic | Handled in firmware (`+86400 s`, leap-year validation) | Verified in code |

---

## 11. Repository Structure

```text
.
├── README.md
├── .gitignore
├── SmartGate - Authorized Visitor Management System with Password-Protected RTC Configuration.pdf
├── logs/
│   └── LOG_file.TXT                     # Captured UART0 audit log
├── images/
│   ├── 01-hardware-setup-top-view.jpeg
│   ├── 02-hardware-wiring-overview.jpeg
│   ├── 03-lcd-startup-banner.jpeg
│   ├── 04-lcd-rtc-idle-display.jpeg
│   ├── 05-lcd-visitor-id-input.jpeg
│   ├── 06-lcd-entry-confirmed.jpeg
│   ├── 07-lcd-admin-password-prompt.jpeg
│   ├── 08-lcd-auth-success.jpeg
│   ├── 09-lcd-admin-menu.jpeg
│   ├── 10-lcd-admin-update-day.jpeg
│   ├── 11-proteus-simulation-schematic.png
│   ├── 12-keypad-pin-mapping.png
│   ├── 13-system-architecture-diagram.jpeg
│   └── 14-system-flowchart-diagram.jpeg
└── REQUIRED_FILE_FOR_PROJECT_FINAL/
    └── REQUIRED_FILE_FOR_PROJECT/
        ├── smart_gate.c / .h            # Main entry, boot password, SW1/SW2 polling, config macros
        ├── entry_mode.c / .h            # Flash ID list, duplicate and capacity checks
        ├── exit_mode.c / .h             # Active visitor search, duration math, record removal
        ├── admin_mode.c / .h            # Admin auth, RTC menu, leap-year validation, LCD clock
        ├── intrupt_inti.c / .h          # EINT1 (P0.14) and VIC channel 15 setup and ISR
        ├── keypad.c / .h                # 4x4 matrix scanning and 20 ms debounce
        ├── lcd_init.c / .h              # 8-bit 16x2 LCD driver (cmd, data, string, int, float)
        ├── rtc_init.c / .h              # LPC2148 RTC initialization
        ├── uart.c / .h                  # UART0 9600-8N1 TX/RX driver
        └── delay.c / .h                 # Microsecond, millisecond and second delays
```

---

## 12. Build and Flash Guide

### Requirements

| Tool | Purpose |
| :--- | :--- |
| Keil µVision (with ARM7 support) | Compile the project |
| Flash Magic | Program the board over UART0 (ISP) |
| PuTTY / Tera Term | View the UART0 audit log |
| LPC2148 development board, 4x4 keypad, USB-serial cable | Hardware |

### Steps

1. **Create the Keil project**
   - Select device **NXP LPC2148** and include the standard `Startup.s`.
   - Add all `.c` and `.h` files from `REQUIRED_FILE_FOR_PROJECT_FINAL/REQUIRED_FILE_FOR_PROJECT/`.
2. **Configure target options**
   - Set **Target > Xtal (MHz)** to `12.0`.
   - Under **Output**, enable **Create HEX File**.
3. **Build**
   - Press `F7` and confirm `0 Error(s)`.
4. **Flash with Flash Magic**
   - Put the board in **ISP mode** and connect UART0 to the PC.
   - Select `LPC2148`, the correct COM port, `9600` baud and `12.000` MHz oscillator.
   - Load the `.hex` file and click **Start**.
5. **Run**
   - Switch ISP mode off and press **RST**.
   - Open a serial terminal at `9600 8N1` to watch the audit log.

### Troubleshooting

| Problem | Likely cause | Fix |
| :--- | :--- | :--- |
| Flash Magic cannot connect | ISP mode not enabled or wrong COM port | Enable ISP, check the COM port and cable |
| LCD shows blocks or nothing | Wrong wiring or contrast | Recheck RS/EN/D0-D7 wiring, adjust the contrast knob |
| Garbled UART text | Wrong baud rate or crystal setting | Use `9600 8N1` and 12 MHz crystal setting |
| Keypad keys wrong | Row/column wires swapped | Verify `P1.16-P1.19` (rows) and `P1.20-P1.23` (columns) |
| Admin mode does not start | `EINT1` wiring or pull-up missing | Check `P0.14` connection and the pull-up resistor |

---

## 13. Limitations and Future Scope

### Advantages

- Standalone operation with instant feedback on the LCD and keypad.
- Blocks unauthorized entries, duplicate check-ins and invalid check-outs.
- RTC configuration is protected by a hardware interrupt and a password.
- Timestamped UART0 logs give a complete audit trail on the PC.

### Current Limitations

- Visitor IDs and passwords are hardcoded in Flash.
- Active visitor records (`old[10]`) live in volatile RAM and are lost on power-off.
- Historical logs depend on an external PC terminal.
- Admin Mode runs inside the `EINT1` interrupt handler, so the main loop is paused while it is active.

### Future Scope

- **I2C EEPROM (for example AT24C256):** keep IDs, credentials and logs across power cycles.
- **Dynamic user management:** add or remove IDs and change passwords from Admin Mode without reflashing.
- **Wi-Fi / cloud (ESP8266):** sync occupancy and logs to a web dashboard, with NTP time sync.
- **RFID / biometric input:** replace manual keypad ID entry with contactless badges.
- **Admin menu in the main loop:** use the interrupt only to set a flag, and handle the menu outside the ISR.

---

## 14. Documentation

- **Project Report & Milestone Specification:** `SmartGate - Authorized Visitor Management System with Password-Protected RTC Configuration.pdf`
- **Captured Hardware Serial Log:** `logs/LOG_file.TXT`

---

## 15. Author and License

**Author:** Axay  
**GitHub:** [AxayRam](https://github.com/AxayRam)

**License:** add a `LICENSE` file (for example MIT) and update this section.

If this project helped you, consider giving the repository a star.
