<div align="center">

# SmartGate: Authorized Visitor Management System with Password-Protected RTC Configuration

![MCU](https://img.shields.io/badge/MCU-NXP%20LPC2148%20(ARM7TDMI--S)-blue.svg)
![Language](https://img.shields.io/badge/Language-Embedded%20C%20(Register--Level)-brightgreen.svg)
![IDE](https://img.shields.io/badge/IDE-Keil%20%C2%B5Vision-orange.svg)
![Peripherals](https://img.shields.io/badge/Peripherals-16x2%20LCD%20%7C%204x4%20Keypad%20%7C%20RTC%20%7C%20UART0%20%7C%20EINT1-purple.svg)

**An ARM7 (LPC2148) standalone visitor access control, occupancy tracking, and audit logging system with interrupt-driven, password-protected Real-Time Clock (RTC) configuration.**

</div>

---

## Table of Contents

| # | Section | Overview |
| :---: | :--- | :--- |
| **1** | [Project Overview & Objectives](#1-project-overview--objectives) | Core goals, security features & system capabilities |
| **2** | [Hardware Setup Photos](#2-hardware-setup-photos) | Full LPC2148 board setup & peripheral wiring photos |
| **3** | [System Architecture](#3-system-architecture) | End-to-end hardware & firmware block diagram |
| **4** | [Pin Diagram & Hardware Connections](#4-pin-diagram--hardware-connections) | Visual pinout, ASCII schematic, pin table & clocks |
| **5** | [Complete System Workflow](#5-complete-system-workflow) | Full state flowchart for Boot, Entry, Exit & Admin modes |
| **6** | [Step-by-Step Operation & Live LCD Output](#6-step-by-step-operation--live-lcd-output) | Operational walkthrough with live 16×2 LCD photos |
| **7** | [Keypad Layout & Demo Credentials](#7-keypad-layout--demo-credentials) | 4×4 matrix keymap, passwords & authorized Visitor IDs |
| **8** | [Sample UART0 Serial Terminal Logs](#8-sample-uart0-serial-terminal-logs) | Captured 9600 8N1 PC terminal audit log output |
| **9** | [Repository & Code Structure](#9-repository--code-structure) | Directory layout & module-by-module file breakdown |
| **10** | [Build & Flash Guide (Keil µVision + Flash Magic)](#10-build--flash-guide-keil-µvision--flash-magic) | Step-by-step compilation and ISP flashing instructions |
| **11** | [Validation Checklist](#11-validation-checklist) | Verified functional & edge-case test results |
| **12** | [Advantages, Limitations & Future Scope](#12-advantages-limitations--future-scope) | Strengths, current constraints & planned upgrades |
| **13** | [Project Documentation](#13-project-documentation) | Complete project report & milestone specification PDF |

---

## 1. Project Overview & Objectives

**SmartGate** is built on the **NXP LPC2148 (ARM7TDMI-S)** microcontroller using register-level Embedded C. It controls gate access for predefined authorized visitors, maintains live occupancy and visit duration, and exposes timestamped audit trails on a PC serial terminal.

### Key Objectives
- **Password-Gated Boot:** Require a 4-digit startup password (`2508`) before entering User Mode, locking the system for 30 seconds after 3 consecutive failed attempts.
- **Flash-Based Visitor Validation:** Accept 6-character alphanumeric Visitor IDs (`A26BC0`–`A26BC9`) via a 4×4 matrix keypad and reject unauthorized IDs.
- **Entry & Exit Tracking:** Use dedicated switches (`SW1` and `SW2`) to register authorized entries and exits, blocking duplicate entries, unknown exits, and over-capacity entries (`GATE FULL` at 10 active visitors).
- **Duration Calculation:** Timestamp every transaction using the internal **RTC (32.768 kHz)** and calculate stay duration (`HH:MM:SS`) on exit, including midnight rollover handling.
- **Interrupt-Driven Admin RTC Configuration:** Trigger Administrator Mode via external hardware interrupt **`EINT1` (`SW3` on `P0.14`)**, protected by an admin password (`1111`), with leap-year-aware calendar date and time updates.
- **Dual Monitoring:** Display prompts, clock, and status on a **16×2 LCD (JHD 162A)** while transmitting full timestamped logs over **UART0 (9600 baud, 8N1)**.

---

## 2. Hardware Setup Photos

Implemented and tested on a **Vector India ARM7 (LPC2148) Advanced Development Board (Series 1.1)** with a 16×2 LCD, external 4×4 membrane keypad, active-low push buttons, onboard 32.768 kHz RTC crystal, and DB9 RS-232 (`ADM232` / `MAX232`) UART0 interface.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/01-hardware-setup-top-view.jpeg" alt="SmartGate LPC2148 Full Hardware Setup Top View" width="420" />
      <br />
      <b>Full Hardware Setup (Top View)</b><br />
      <sub>LPC2148 Board, 16x2 LCD, 4x4 Keypad, SW1/SW2/SW3, USB Power & UART0 DB9</sub>
    </td>
    <td align="center">
      <img src="images/02-hardware-wiring-overview.jpeg" alt="SmartGate LPC2148 Peripheral Wiring Overview" width="320" />
      <br />
      <b>Peripheral & Jumper Wiring Overview</b><br />
      <sub>Port 0 LCD/UART/EINT1 & Port 1 Keypad/Switch Interfacing</sub>
    </td>
  </tr>
</table>
</div>

---

## 3. System Architecture

```mermaid
flowchart LR
    subgraph Inputs["User & Control Inputs"]
        KP["4x4 Matrix Keypad\nP1.16-P1.19 Rows | P1.20-P1.23 Cols\nID, Password & RTC Input"]
        SW1["SW1 - Entry Switch\nP1.24 Active-Low"]
        SW2["SW2 - Exit Switch\nP1.25 Active-Low"]
        SW3["SW3 - Admin Interrupt\nP0.14 / EINT1 Falling-Edge"]
    end

    subgraph MCU["NXP LPC2148 (ARM7TDMI-S | CCLK 60 MHz, PCLK 15 MHz)"]
        FLASH["Flash Program Memory\nAuthorized IDs A26BC0-A26BC9\nSystem & Admin Passwords"]
        VIC["VIC & EINT1 ISR\nChannel 15, Slot 0"]
        RTC["On-Chip RTC\nExternal 32.768 kHz Crystal"]
        LOGIC["Core Firmware Logic\nValidation, Duration & Leap-Year Check"]
        RAM["RAM Visitor Records\nold[10] & Occupancy Count l"]
    end

    subgraph Outputs["Local & PC Outputs"]
        LCD["16x2 Character LCD (JHD 162A)\nD0-D7: P0.16-P0.23 | RS: P0.8 | EN: P0.9"]
        UART["UART0 -> MAX232 -> PC Terminal\nTXD0: P0.0 | RXD0: P0.1 | 9600 8N1"]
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

## 4. Pin Diagram & Hardware Connections

### Visual Pin Connection Diagram

```mermaid
flowchart LR
    subgraph P0["LPC2148 Port 0"]
        P0_0["P0.0 (TXD0)"]
        P0_1["P0.1 (RXD0)"]
        P0_8["P0.8 (GPIO Out)"]
        P0_9["P0.9 (GPIO Out)"]
        P0_14["P0.14 (EINT1)"]
        P0_16_23["P0.16 - P0.23 (GPIO Out)"]
    end

    subgraph P1["LPC2148 Port 1"]
        P1_16_19["P1.16 - P1.19 (GPIO Out)"]
        P1_20_23["P1.20 - P1.23 (GPIO In)"]
        P1_24["P1.24 (GPIO In)"]
        P1_25["P1.25 (GPIO In)"]
    end

    subgraph EXT["External Peripherals"]
        MAX["MAX232 -> PC DB9\n(9600 baud, 8N1)"]
        LCD_C["16x2 LCD Control\nRS & EN (RW = GND)"]
        LCD_D["16x2 LCD Data Bus\nD0 - D7 (8-Bit Mode)"]
        SW3_B["SW3 Admin Button\n(Active-Low + Pull-Up)"]
        KP_R["4x4 Keypad Rows\nR0 - R3"]
        KP_C["4x4 Keypad Columns\nC0 - C3"]
        SW1_B["SW1 Entry Button\n(Active-Low)"]
        SW2_B["SW2 Exit Button\n(Active-Low)"]
    end

    P0_0 --> MAX
    MAX --> P0_1
    P0_8 --> LCD_C
    P0_9 --> LCD_C
    P0_16_23 --> LCD_D
    SW3_B --> P0_14
    P1_16_19 --> KP_R
    KP_C --> P1_20_23
    SW1_B --> P1_24
    SW2_B --> P1_25
```

### LPC2148 Hardware Pinout Schematic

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
  LCD D0 - D7 -------> | P0.16 - P0.23 (8-Bit Bus)  P1.25  | <----- SW2 (Exit Switch)
                       |                                   |
  32.768 kHz XTAL ---> | RTCX1 / RTCX2 (On-Chip RTC)       |
  12 MHz XTAL -------> | XTAL1 / XTAL2 (CCLK 60MHz/PCLK15M)|
                       +-----------------------------------+
```

### Pin Configuration Table

| Peripheral / Signal | LPC2148 Pin(s) | Direction / Function | Configuration Details | Source File |
| :--- | :--- | :--- | :--- | :--- |
| **LCD Data `D0–D7`** | `P0.16 – P0.23` | GPIO Output | 8-bit parallel data bus (`PINSEL1` GPIO) | `lcd_init.c` |
| **LCD `RS` / `EN`** | `P0.8` (`RS`), `P0.9` (`EN`) | GPIO Output | Control pins (`RW` grounded for write-only) | `lcd_init.c` |
| **Keypad Rows (`R0–R3`)** | `P1.16 – P1.19` | GPIO Output | Active-low row scanning | `keypad.c` |
| **Keypad Columns (`C0–C3`)** | `P1.20 – P1.23` | GPIO Input | Column read with 20 ms debounce | `keypad.c` |
| **SW1 (Visitor Entry)** | `P1.24` | GPIO Input | Active-low switch, 10 ms debounce | `smart_gate.c` |
| **SW2 (Visitor Exit)** | `P1.25` | GPIO Input | Active-low switch, 10 ms debounce | `smart_gate.c` |
| **SW3 (Admin Interrupt)** | `P0.14` (`EINT1`) | External IRQ | Falling-edge triggered, VIC Ch. 15, Slot 0 (`0x2F`) | `intrupt_inti.c` |
| **UART0 `TXD0` / `RXD0`** | `P0.0` / `P0.1` | Serial UART | `9600` baud, 8-bit, No parity, 1 stop (`8N1`) | `uart.c` |
| **RTC Clock** | `RTCX1` / `RTCX2` | Internal RTC | External 32.768 kHz crystal (`CCR = 0x11`) | `rtc_init.c` |

### Clock & Prescaler Settings (`smart_gate.h`)
- **Crystal (`CCLK` macro):** `12 MHz`
- **PLL Clock (`PLL`):** `12 MHz * 5 = 60 MHz`
- **Peripheral Clock (`PCLK`):** `60 MHz / 4 = 15 MHz`
- **UART0 Divisor:** `15,000,000 / (16 * 9600) = 97`

---

## 5. Complete System Workflow

```mermaid
flowchart TD
    START(["Power On / Reset"]) --> INIT["Initialize Peripherals:\nEINT1/VIC, RTC, UART0, Keypad, LCD"]
    INIT --> BANNER["Display SMART_GATE & SYSTEM ON..\nSend Boot Banner over UART0"]
    BANNER --> SYSPASS["Prompt SYS_ENT_PASS on LCD\nRead 4-Digit Password (2508)"]

    SYSPASS --> CHK_SYS{"Password\nCorrect?"}
    CHK_SYS -- "No (< 3 tries)" --> WRONG_SYS["Display wrong_pass N times"] --> SYSPASS
    CHK_SYS -- "No (3 tries)" --> LOCK30["Lock System 30s\nLog SYSTEM LOCK 30s to UART0"] --> SYSPASS
    CHK_SYS -- "Yes" --> IDLE["Main Loop: Display Live RTC\nHH:MM:SS DAY / DD/MM/YYYY"]

    IDLE --> POLL_SW{"Switch\nPressed?"}

    POLL_SW -- "SW1 (P1.24)" --> ENT_CAP{"Occupancy\nl >= 10?"}
    ENT_CAP -- "Yes" --> ENT_FULL["Display & Log GATE FULL"] --> IDLE
    ENT_CAP -- "No" --> ENT_ID["Read 6-Char ID (Enter_ID:A00BC0)"]
    ENT_ID --> ENT_VAL{"Valid ID &\nNot Inside?"}
    ENT_VAL -- "Valid & Outside" --> ENT_OK["Save Timestamp in old[l], l++\nLCD: ENTRY_CONFIRM | UART0 Log"] --> IDLE
    ENT_VAL -- "Already Inside" --> ENT_DUP["LCD: ALREADY INSIDE | UART0 Log"] --> IDLE
    ENT_VAL -- "Unknown ID" --> ENT_INV["LCD: INVALID ID | UART0 Log"] --> IDLE

    POLL_SW -- "SW2 (P1.25)" --> EXT_EMP{"Occupancy\nl == 0?"}
    EXT_EMP -- "Yes" --> EXT_NONE["LCD: NO MEMBER INSIDE"] --> IDLE
    EXT_EMP -- "No" --> EXT_ID["Read 6-Char ID (EXIT_ID:A00BC0)"]
    EXT_ID --> EXT_FND{"Found in\nold[0..l-1]?"}
    EXT_FND -- "Yes" --> EXT_OK["Compute Duration HH:MM:SS\nShift old[], l--\nLCD: EXIT_CONFIRM | UART0 Log"] --> IDLE
    EXT_FND -- "No" --> EXT_NO["LCD: NO_ENTRY_AVAIL | UART0 Log"] --> IDLE

    POLL_SW -- "SW3 (EINT1 P0.14)" --> ADM_PASS["Log ADMIN REQU\nPrompt ADMIN_ENT_PASS (1111)"]
    ADM_PASS --> CHK_ADM{"Admin Pass\nCorrect?"}
    CHK_ADM -- "No (< 3 tries)" --> ADM_WRG["Display wrong_pass N time"] --> ADM_PASS
    CHK_ADM -- "No (3 tries)" --> ADM_FAIL["Display auth fail\nLog AUTHENTICATION FAIL"] --> ADM_PASS
    CHK_ADM -- "Yes" --> ADM_MENU["Log Old RTC\nMenu: 1=rtc 2=day 3=ex 4=date 5=time"]
    ADM_MENU -- "1, 2, 4, 5" --> ADM_UPD["Update & Validate Day/Date/Time\n(Leap-Year Aware)"] --> ADM_MENU
    ADM_MENU -- "3 (Exit)" --> ADM_EXIT["Log New RTC to UART0\nReturn from EINT1 ISR"] --> IDLE
```

---

## 6. Step-by-Step Operation & Live LCD Output

### Phase 1: Startup Banner & Normal RTC Idle Mode
1. On boot, `main()` initializes `EINT1`, RTC, UART0, Keypad, and LCD, then displays `SMART_GATE` and `SYSTEM ON..`.
2. After entering the system startup password (`2508`), the main loop continuously calls `print()` to show live time, weekday, and date on the 16×2 LCD.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/03-lcd-startup-banner.jpeg" alt="LCD Startup Banner SMART_GATE" width="360" />
      <br />
      <b>1. System Startup Banner</b><br />
      <sub>LCD displays <code>SMART_GATE</code> on initialization</sub>
    </td>
    <td align="center">
      <img src="images/04-lcd-rtc-idle-display.jpeg" alt="LCD Live RTC Idle Display" width="360" />
      <br />
      <b>2. Normal Idle RTC Display</b><br />
      <sub>Live time, weekday &amp; date: <code>17:17:17 WEDNES</code> / <code>03/12/2026</code></sub>
    </td>
  </tr>
</table>
</div>

---

### Phase 2: Visitor Entry & Exit Mode (`SW1` / `SW2`)
- **Entry (`SW1` on `P1.24`):** Prompts `Enter_ID:A00BC0`. The user types a 6-character ID (with `*` acting as backspace). Valid IDs (`A26BC0`–`A26BC9`) not already inside are timestamped into `old[l]`, `l` is incremented, `SUCCESS.. / ENTRY_CONFIRM` appears on the LCD, and UART0 logs the entry. Duplicate entries display `ALREADY INSIDE`; unknown IDs display `INVALID ID`; full capacity (`l == 10`) displays `GATE FULL`.
- **Exit (`SW2` on `P1.25`):** Prompts `EXIT_ID:A00BC0`. If found in `old[0..l-1]`, calculates stay duration `HH:MM:SS` (handling midnight rollover via `+86400s`), displays `SUCCESS.. / EXIT_CONFIRM`, removes the record via `memmove()`, decrements `l`, and logs exit + duration to UART0.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/05-lcd-visitor-id-input.jpeg" alt="LCD Visitor ID Input Screen" width="360" />
      <br />
      <b>3. Visitor ID Input (<code>SW1</code> Entry Mode)</b><br />
      <sub>Entering 6-character ID <code>A26BC...</code> via 4x4 keypad</sub>
    </td>
    <td align="center">
      <img src="images/06-lcd-entry-confirmed.jpeg" alt="LCD Entry Confirmed Screen" width="360" />
      <br />
      <b>4. Entry Confirmed</b><br />
      <sub>Authorized ID accepted: <code>SUCCESS..</code> / <code>ENTRY_CONFIRM</code></sub>
    </td>
  </tr>
</table>
</div>

---

### Phase 3: Interrupt-Driven Admin Mode (`SW3` / `EINT1` on `P0.14`)
1. Pressing **SW3** fires `ext0_virq0_isr()`, logs `ADMIN REQU` over UART0, and opens `menu()`.
2. The admin enters password `1111` (masked as `*` on LCD). Three failures display `auth fail` and log `AUTHENTICATION FAIL` to UART0.
3. Upon authentication (`correct_pass`), the old RTC value is logged to UART0 and the 5-option menu appears (`1=rtc 2=day 3=ex` / `4=date 5=time`).
4. Validated updates support Year (`2000–2099`), Month (`1–12`), Day of Month (`1–28/29/30/31` with leap-year validation), Weekday (`0–6`), Hour (`0–12`), Minute (`0–59`), and Second (`0–59`). Selecting `3` logs the new RTC value and exits Admin Mode.

<div align="center">
<table>
  <tr>
    <td align="center">
      <img src="images/07-lcd-admin-password-prompt.jpeg" alt="LCD Admin Password Prompt" width="360" />
      <br />
      <b>5. Masked Admin Password Prompt</b><br />
      <sub><code>ADMIN_ENT_PASS</code> with masked <code>***_</code> input</sub>
    </td>
    <td align="center">
      <img src="images/08-lcd-auth-success.jpeg" alt="LCD Authentication Success" width="360" />
      <br />
      <b>6. Authentication Verified</b><br />
      <sub>LCD confirms <code>correct_pass</code> before opening Admin Menu</sub>
    </td>
  </tr>
  <tr>
    <td align="center">
      <img src="images/09-lcd-admin-menu.jpeg" alt="LCD Admin RTC Configuration Menu" width="360" />
      <br />
      <b>7. Admin Configuration Menu</b><br />
      <sub><code>1=rtc 2=day 3=ex</code> / <code>4=date 5=time</code></sub>
    </td>
    <td align="center">
      <img src="images/10-lcd-admin-update-day.jpeg" alt="LCD Admin Update Day Prompt" width="360" />
      <br />
      <b>8. Updating RTC Day of Week</b><br />
      <sub><code>enter_day_0-6</code> (0=SUN through 6=SATUR)</sub>
    </td>
  </tr>
</table>
</div>

---

## 7. Keypad Layout & Demo Credentials

### 4×4 Matrix Keypad Mapping (`keypad.c`)

| Row / Col | Col 0 (`P1.20`) | Col 1 (`P1.21`) | Col 2 (`P1.22`) | Col 3 (`P1.23`) |
| :--- | :---: | :---: | :---: | :---: |
| **Row 0 (`P1.16`)** | `1` | `2` | `3` | `A` |
| **Row 1 (`P1.17`)** | `4` | `5` | `6` | `B` |
| **Row 2 (`P1.18`)** | `7` | `8` | `9` | `C` |
| **Row 3 (`P1.19`)** | `*` *(Backspace)* | `0` | `#` *(Confirm)* | `D` |

### Default Laboratory Demo Constants

| Parameter | Value in Firmware | Source File |
| :--- | :--- | :--- |
| **System Startup Password** | `2508` | `smart_gate.c` (`pass1`) |
| **Admin Mode Password** | `1111` | `admin_mode.c` (`pass`) |
| **Authorized Visitor IDs** | `A26BC0` – `A26BC9` (10 IDs) | `entry_mode.c` (`ID_ARRAY`) |
| **Max Active Occupancy** | `10` simultaneous visitors | `smart_gate.h` (`old[10]`) |
| **UART0 Settings** | `9600` baud, `8N1` | `smart_gate.h` / `uart.c` |

---

## 8. Sample UART0 Serial Terminal Logs

Connect any PC serial terminal (PuTTY, Tera Term, or HyperTerminal) at **`9600` baud, 8 data bits, No parity, 1 stop bit (`8N1`)**:

```text
------------------------------------------
------------------------------------------
               SMART GATE                 
------------------------------------------
------------------------------------------
SYSTEM ON..
------------------------------------------

------------------------------------------
TIME:17:15:00
DATE:03/12/2026
DAY:WED
------------------------------------------
USER MODE
------------------------------------------

ENTRY_CONFIRM=A26BC0
------------------------------------------
ID:A26BC0
TIME:17:17:17
DATE:03/12/2026
DAY:WED
INSIDE=01
------------------------------------------

EXIT DONE= A26BC0
------------------------------------------
ID:A26BC0
TIME:17:45:30
DATE:03/12/2026
DAY:WED
DURATION:00:28:13
INSIDE=00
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
TIME:17:46:10
DATE:03/12/2026
DAY:WED
------------------------------------------

------------------------------------------
new
------------------------------------------
------------------------------------------
TIME:17:50:00
DATE:03/12/2026
DAY:WED
------------------------------------------
```

---

## 9. Repository & Code Structure

```text
├── README.md
├── .gitignore
├── SmartGate - Authorized Visitor Management System with Password-Protected RTC Configuration.pdf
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
│   └── 10-lcd-admin-update-day.jpeg
└── REQUIRED_FILE_FOR_PROJECT_FINAL/
    └── REQUIRED_FILE_FOR_PROJECT/
        ├── smart_gate.c / smart_gate.h     # Main entry, boot password, SW1/SW2 polling & config macros
        ├── entry_mode.c / entry_mode.h     # Flash ID list (A26BC0-A26BC9), duplicate/capacity checks
        ├── exit_mode.c / exit_mode.h       # Active visitor search, duration math & record removal
        ├── admin_mode.c / admin_mode.h     # Admin auth, RTC menu, leap-year validation & LCD clock
        ├── intrupt_inti.c / intrupt_inti.h # EINT1 (P0.14) + VIC Channel 15 setup and ISR
        ├── keypad.c / keypad.h             # 4x4 matrix scanning and 20 ms key debounce
        ├── lcd_init.c / lcd_init.h         # 8-bit 16x2 LCD driver (cmd, data, str, int, float)
        ├── rtc_init.c / rtc_init.h         # LPC2148 / LPC2129 RTC clock initialization
        ├── uart.c / uart.h                 # UART0 9600-8N1 TX/RX driver
        └── delay.c / delay.h               # Microsecond, millisecond & second delay routines
```

---

## 10. Build & Flash Guide (Keil µVision + Flash Magic)

1. **Create Keil µVision Project:**
   - Select target device **NXP LPC2148** (`Philips LPC2148`) and include the standard `Startup.s` file.
   - Add all `.c` and `.h` files from `REQUIRED_FILE_FOR_PROJECT_FINAL/REQUIRED_FILE_FOR_PROJECT/` to your Source Group.
2. **Configure Target Settings:**
   - Set **Target -> Xtal (MHz)** to `12.0`.
   - Under **Output**, check **Create HEX File**.
3. **Compile & Build:**
   - Build the project (`F7`) and verify `0 Error(s)`.
4. **Flash Firmware via Flash Magic:**
   - Enable **ISP** mode on the LPC2148 board, connect UART0 to your PC, open **Flash Magic**, select `LPC2148`, COM port, `9600` baud, and `12.000` MHz oscillator, load the `.hex` file, and click **Start**.
   - Disable ISP mode, press **RST**, and monitor UART0 at `9600 8N1`.

---

## 11. Validation Checklist

- [x] Startup banner (`SMART_GATE` / `SYSTEM ON..`) and boot password (`2508`) with 30 s lockout on 3 failures
- [x] Continuous live RTC time, weekday, and date display on 16×2 LCD
- [x] Authorized ID entry (`A26BC0`–`A26BC9`) and rejection of unregistered IDs
- [x] Duplicate entry rejection (`ALREADY INSIDE`) and invalid exit rejection (`NO MEMBER INSIDE` / `NO_ENTRY_AVAIL`)
- [x] Stay duration calculation (`HH:MM:SS`) with midnight rollover support
- [x] `EINT1` (`P0.14`) interrupt entering password-protected (`1111`) Admin Mode
- [x] Leap-year-aware calendar date, weekday, and time editing with `old` / `new` RTC UART0 logging

---

## 12. Advantages, Limitations & Future Scope

### Advantages
- Standalone operation with instant local feedback on the 16×2 LCD and 4×4 keypad.
- Prevents unauthorized entry, duplicate check-ins, and invalid check-outs.
- Protects RTC configuration using a hardware external interrupt and password authentication.
- Generates timestamped UART0 audit logs for PC-side capture.

### Limitations
- Authorized Visitor IDs and passwords are hardcoded in Flash program memory.
- Active visitor records (`old[10]`) reside in volatile RAM and reset on power loss.
- Historical log storage relies on an external PC serial terminal.

### Future Scope
- **External I2C EEPROM (e.g., AT24C256):** Persist authorized IDs, credentials, and historical logs across power cycles.
- **Dynamic User Management:** Add/remove Visitor IDs and change passwords directly from Admin Mode without reflashing.
- **Wi-Fi / Cloud Connectivity (ESP8266):** Sync occupancy/audit logs to a web dashboard and enable NTP time sync.
- **RFID / Biometric Integration:** Upgrade from manual keypad ID entry to contactless RFID badges.

---

## 13. Project Documentation

The complete project report and milestone specification PDF is included in the repository root as:
`SmartGate - Authorized Visitor Management System with Password-Protected RTC Configuration.pdf`
