# SmartGate: Authorized Visitor Management System with Password-Protected RTC Configuration

![MCU](https://img.shields.io/badge/MCU-NXP%20LPC2148%20(ARM7TDMI--S)-blue.svg)
![Language](https://img.shields.io/badge/Language-Embedded%20C%20(Register--Level)-brightgreen.svg)
![IDE](https://img.shields.io/badge/IDE-Keil%20%C2%B5Vision-orange.svg)
![Interface](https://img.shields.io/badge/Peripherals-16x2%20LCD%20%7C%204x4%20Keypad%20%7C%20RTC%20%7C%20UART0-purple.svg)

**SmartGate** is an **ARM7 (LPC2148)** embedded visitor access control and occupancy tracking system written in register-level Embedded C. It validates 6-character Visitor IDs entered on a **4×4 matrix keypad** against an authorized Flash-resident database, records timestamped entries and exits using the **on-chip Real-Time Clock (RTC)**, calculates stay duration (including midnight rollover), displays real-time prompts on a **16×2 character LCD**, transmits detailed audit logs over **UART0 (9600 baud, 8N1)** to a PC serial terminal, and protects RTC date/time configuration behind a **hardware external interrupt (`EINT1`)** and password-authenticated **Administrator Mode**.

---

## Table of Contents

- [Project Overview & Objectives](#project-overview--objectives)
- [Hardware Setup](#hardware-setup)
- [System Architecture](#system-architecture)
- [Hardware Requirements & Pin Configuration](#hardware-requirements--pin-configuration)
- [Repository & Code Structure](#repository--code-structure)
- [Step-by-Step Operation & Live LCD Output](#step-by-step-operation--live-lcd-output)
- [Keypad Layout & Demo Credentials](#keypad-layout--demo-credentials)
- [Sample UART0 Serial Terminal Logs](#sample-uart0-serial-terminal-logs)
- [Build & Flash Guide (Keil µVision + Flash Magic)](#build--flash-guide-keil-µvision--flash-magic)
- [Validation Checklist](#validation-checklist)
- [Advantages, Limitations & Future Scope](#advantages-limitations--future-scope)
- [Project Documentation](#project-documentation)

---

## Project Overview & Objectives

SmartGate operates as a standalone gate access controller on an LPC2148 development board:

- **Password-Gated Startup:** Requires a 4-digit system startup password (`2508`) on boot with masked (`*`) entry and a 30-second lockout after 3 consecutive failed attempts.
- **Authorized Visitor Validation:** Accepts 6-character alphanumeric IDs (`A26BC0`–`A26BC9`) via a 4×4 keypad and validates them against `ID_ARRAY` stored in read-only program memory.
- **Entry & Exit Management:** Dedicated push-button switches (`SW1` and `SW2`) trigger Entry Mode and Exit Mode, preventing duplicate entries, invalid exits, and over-capacity (`GATE FULL` at 10 active visitors).
- **Duration & Occupancy Tracking:** Maintains active visitor records in RAM, increments/decrements occupancy (`INSIDE=XX`), and computes stay duration (`HH:MM:SS`) on exit, including midnight rollover handling.
- **Interrupt-Driven Admin RTC Configuration:** Pressing `SW3` triggers `EINT1` (`P0.14`, VIC Channel 15) to enter a password-protected (`1111`) Administrator Menu for updating RTC day, date (with leap-year validation), and time.
- **Dual Monitoring:** Local feedback via a **16×2 LCD (JHD 162A)** and timestamped event auditing over **UART0** to a PC terminal.

---

## Hardware Setup

The system was implemented and tested on a **Vector India ARM7 (LPC2148) Advanced Development Board (Series 1.1)** interfaced with a **JHD 162A 16×2 LCD**, an external **4×4 membrane matrix keypad**, **active-low push buttons**, an onboard **32.768 kHz RTC crystal**, and **RS-232 / UART0** via **ADM232 / MAX232**.

| Full Hardware Setup (Top View) | Peripheral & Jumper Wiring Overview |
| :---: | :---: |
| ![Hardware Setup Top View](images/01-hardware-setup-top-view.jpeg) | ![Hardware Wiring Overview](images/02-hardware-wiring-overview.jpeg) |

---

## System Architecture

```mermaid
flowchart LR
    subgraph Inputs["User & Control Inputs"]
        KP["4x4 Matrix Keypad\n(P1.16-P1.19 Rows, P1.20-P1.23 Cols)\nID, Password & RTC Input"]
        SW1["SW1 - Entry Switch\n(P1.24 Active-Low)"]
        SW2["SW2 - Exit Switch\n(P1.25 Active-Low)"]
        SW3["SW3 - Admin Interrupt\n(P0.14 / EINT1 Falling-Edge)"]
    end

    subgraph MCU["NXP LPC2148 (ARM7TDMI-S | CCLK 60 MHz, PCLK 15 MHz)"]
        FLASH["Flash Program Memory\nAuthorized IDs (A26BC0-A26BC9)\nSystem & Admin Passwords"]
        VIC["VIC & EINT1 ISR\n(Channel 15, Slot 0)"]
        RTC["On-Chip RTC\n(External 32.768 kHz Crystal)"]
        LOGIC["Entry / Exit / Auth Logic\nDuration & Leap-Year Validation"]
        RAM["RAM Visitor Table\nold[10] & Occupancy Count (l)"]
    end

    subgraph Outputs["Local & PC Outputs"]
        LCD["16x2 Character LCD (JHD 162A)\n8-bit Data (P0.16-P0.23), RS (P0.8), EN (P0.9)"]
        UART["UART0 -> MAX232 -> PC Terminal\n(P0.0 TXD0, P0.1 RXD0 | 9600 8N1)"]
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

## Hardware Requirements & Pin Configuration

### Hardware Components

| Component | Purpose |
| :--- | :--- |
| **NXP LPC2148 Development Board** | ARM7TDMI-S 32-bit microcontroller |
| **16×2 Character LCD (JHD 162A)** | Local status, prompts, clock & error display |
| **4×4 Matrix Keypad** | Alphanumeric Visitor ID, password & RTC input |
| **SW1 & SW2 Push Buttons** | Visitor Entry and Exit mode triggers |
| **SW3 Push Button (`EINT1`)** | Hardware external interrupt for Admin Mode |
| **32.768 kHz Crystal + Backup Cell** | Dedicated clock source for the internal RTC |
| **UART0 / MAX232 / DB9 Cable** | RS-232 serial logging to PC (HyperTerminal / PuTTY / Tera Term) |
| **Regulated Power Supply (USB / 5V)** | Board and peripheral power |

### Firmware Pin Mapping (LPC2148)

> [!NOTE]
> The pin table below reflects the exact GPIO and peripheral register configuration implemented in the C firmware (`lcd_init.c`, `keypad.c`, `smart_gate.c`, `intrupt_inti.c`, `uart.c`).

| Peripheral / Signal | LPC2148 Pin(s) | Direction / Mode | Source File |
| :--- | :--- | :--- | :--- |
| **LCD Data `D0–D7`** | `P0.16 – P0.23` | GPIO Output (8-bit mode) | `lcd_init.c` |
| **LCD `RS` / `EN`** | `P0.8` (`RS`), `P0.9` (`EN`) | GPIO Output (`RW` tied to `GND`) | `lcd_init.c` |
| **Keypad Rows (`R0–R3`)** | `P1.16 – P1.19` | GPIO Output | `keypad.c` |
| **Keypad Columns (`C0–C3`)** | `P1.20 – P1.23` | GPIO Input (20 ms debounce) | `keypad.c` |
| **SW1 (Entry Mode)** | `P1.24` | GPIO Input (active-low, 10 ms debounce) | `smart_gate.c` |
| **SW2 (Exit Mode)** | `P1.25` | GPIO Input (active-low, 10 ms debounce) | `smart_gate.c` |
| **SW3 (Admin Mode)** | `P0.14` (`EINT1`) | Falling-edge IRQ (VIC Ch. 15, Slot 0) | `intrupt_inti.c` |
| **UART0 `TXD0` / `RXD0`** | `P0.0` (`TXD0`), `P0.1` (`RXD0`) | UART0 (`9600` baud, `8N1`) | `uart.c` |
| **RTC Clock** | Internal RTC (`CLKSRC=1`, `CLKEN=1`) | External 32.768 kHz oscillator | `rtc_init.c` |

### Clock Configuration (`smart_gate.h`)

- **Crystal / Base Clock (`CCLK` macro):** `12 MHz`
- **PLL Output (`PLL`):** `CCLK * 5` = `60 MHz`
- **Peripheral Clock (`PCLK`):** `PLL / 4` = `15 MHz`
- **UART0 Divisor:** `PCLK / (16 * 9600)` = `97` (`9600 baud, 8N1`)

---

## Repository & Code Structure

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
        ├── smart_gate.c / smart_gate.h     # Main loop, system password gate, SW1/SW2 polling & config macros
        ├── entry_mode.c / entry_mode.h     # Authorized ID database, duplicate/capacity check & entry logging
        ├── exit_mode.c / exit_mode.h       # Active visitor lookup, stay duration math & record removal
        ├── admin_mode.c / admin_mode.h     # Admin auth, RTC menu, leap-year date/time/day updates & LCD clock
        ├── intrupt_inti.c / intrupt_inti.h # EINT1 (P0.14) + VIC Channel 15 interrupt initialization & ISR
        ├── keypad.c / keypad.h             # 4x4 matrix scanning, row/col decoding & 20 ms key debounce
        ├── lcd_init.c / lcd_init.h         # 8-bit 16x2 LCD driver (commands, strings, integers, floats)
        ├── rtc_init.c / rtc_init.h         # LPC2148 / LPC2129 RTC clock initialization
        ├── uart.c / uart.h                 # UART0 9600-8N1 driver (TX char/string, RX char)
        └── delay.c / delay.h               # Software delay routines (us, ms, s)
```

---

## Step-by-Step Operation & Live LCD Output

### 1. System Boot & Startup Authentication

1. On reset, `main()` configures `P1.24` (`SW1`) and `P1.25` (`SW2`) as inputs and initializes `EINT1`/VIC, RTC, UART0, Keypad, and LCD.
2. The LCD shows `SMART_GATE` followed by `SYSTEM ON..`, while UART0 prints the startup banner.
3. The user must enter the 4-digit system password (`2508`) via the keypad (`*` acts as backspace, `#` confirms):
   - **Correct password:** Displays `correct_pass`, logs `USER MODE` with the current RTC timestamp over UART0, and enters the main loop.
   - **Wrong password:** Displays `wrong_pass<N>times`. After **3 failed attempts**, the system locks for **30 seconds** (`SYSTEM LOCK 30s.`) and logs the lockout to UART0.

| Startup Banner (`SMART_GATE`) | Normal Idle RTC Display (`HH:MM:SS DAY` / `DD/MM/YYYY`) |
| :---: | :---: |
| ![LCD Startup Banner](images/03-lcd-startup-banner.jpeg) | ![LCD RTC Idle Display](images/04-lcd-rtc-idle-display.jpeg) |

---

### 2. Normal Idle Mode

In the main `while(1)` loop, `print()` continuously refreshes the 16×2 LCD with the live RTC time and weekday on Line 1 (`HH:MM:SS WEDNES`) and the date on Line 2 (`03/12/2026`), while polling `SW1` (`P1.24`) and `SW2` (`P1.25`).

---

### 3. Visitor Entry Mode (`SW1` — `P1.24`)

1. Pressing **SW1** invokes `entry_mode()`.
2. If occupancy `l >= 10`, it displays `GATE FULL`, logs `GATE FULL` to UART0, and returns.
3. Otherwise, the LCD prompts `Enter_ID:A00BC0` on Line 1. Enter a 6-character ID (e.g., `A26BC0`) using the 4×4 keypad (`*` deletes the last character).
4. The firmware validates the ID against `ID_ARRAY` (`A26BC0`–`A26BC9`) and checks active RAM records `old[0..l-1]`:
   - **Authorized & not inside:** Stores the ID and RTC entry timestamp (`DOM`, `MONTH`, `YEAR`, `HOUR`, `MIN`, `SEC`) into `old[l]`, increments `l`, displays `SUCCESS..` / `ENTRY_CONFIRM`, and transmits `ENTRY_CONFIRM`, timestamp, and `INSIDE=XX` over UART0.
   - **Already inside:** Displays `ALREADY INSIDE` and logs the duplicate attempt to UART0.
   - **Unregistered ID:** Displays `INVALID ID` and logs `NOT FOUND, FAILED` with timestamp to UART0.

| Entering 6-Character Visitor ID (`A26BC...`) | Entry Confirmed (`SUCCESS..` / `ENTRY_CONFIRM`) |
| :---: | :---: |
| ![LCD Visitor ID Input](images/05-lcd-visitor-id-input.jpeg) | ![LCD Entry Confirmed](images/06-lcd-entry-confirmed.jpeg) |

---

### 4. Visitor Exit Mode (`SW2` — `P1.25`)

1. Pressing **SW2** invokes `exit_mode()`.
2. If `l == 0`, it displays `NO MEMBER INSIDE` and logs `NO ENTRY AVAILABLE` to UART0.
3. Otherwise, it prompts `EXIT_ID:A00BC0` and reads the 6-character ID.
4. If the ID is found in `old[0..l-1]`:
   - Computes total stay duration in seconds (`t_out - t_in`, adding `86400` if `d < 0` for midnight rollover) and formats it as `HH:MM:SS`.
   - Displays `SUCCESS..` / `EXIT_CONFIRM` on the LCD.
   - Logs `EXIT DONE= <ID>`, exit timestamp, `DURATION:HH:MM:SS`, and updated `INSIDE=XX` count to UART0.
   - Shifts remaining records via `memmove()` and decrements `l`.
5. If the ID is not currently inside, displays `NO_ENTRY_AVAIL` and logs `NO ENTRY FOUND` to UART0.

---

### 5. Password-Protected Admin Mode (`SW3` — `P0.14 / EINT1`)

1. Pressing **SW3** triggers a falling-edge **EINT1** interrupt (`ext0_virq0_isr`), which logs `ADMIN REQU` to UART0 and calls `menu()`.
2. The LCD prompts `ADMIN_ENT_PASS` and masks digits with `*` (`*` acts as backspace, `#` confirms).
3. Entering the admin password (`1111`) displays `correct_pass`, logs `ENTER ADMIN MODE` and the `old` RTC timestamp to UART0, and opens the 5-option Admin Menu (`1=rtc 2=day 3=ex` / `4=date 5=time`):
   - **`1` — Update Full RTC:** Sequentially updates Day (`0–6`), Time (`HH`, `MM`, `SS`), and Date (`YYYY`, `MM`, `DD`).
   - **`2` — Update Day:** Accepts `0` (`SUN`) through `6` (`SATUR`) and writes `DOW`.
   - **`3` — Exit Admin Mode:** Logs the `new` RTC timestamp to UART0 and returns from Admin Mode.
   - **`4` — Update Date:** Validates Year (`2000–2099`), Month (`1–12`), and Day (`1–max_date`) with full **leap-year awareness** (`(YEAR % 400 == 0) || (YEAR % 4 == 0 && YEAR % 100 != 0)`).
   - **`5` — Update Time:** Validates Hour (`0–12`), Minute (`0–59`), and Second (`0–59`).
4. Three consecutive wrong password attempts display `auth fail` and transmit `AUTHENTICATION FAIL` with timestamp to UART0.

| Admin Password Prompt (`****`) | Authentication Success |
| :---: | :---: |
| ![LCD Admin Password Prompt](images/07-lcd-admin-password-prompt.jpeg) | ![LCD Auth Success](images/08-lcd-auth-success.jpeg) |

| Admin RTC Menu (`1..5`) | Updating Day of Week (`0-6`) |
| :---: | :---: |
| ![LCD Admin Menu](images/09-lcd-admin-menu.jpeg) | ![LCD Admin Update Day](images/10-lcd-admin-update-day.jpeg) |

---

## Keypad Layout & Demo Credentials

### 4×4 Matrix Keypad Mapping (`keypad.c`)

| Row / Col | Col 0 (`P1.20`) | Col 1 (`P1.21`) | Col 2 (`P1.22`) | Col 3 (`P1.23`) |
| :--- | :---: | :---: | :---: | :---: |
| **Row 0 (`P1.16`)** | `1` | `2` | `3` | `A` |
| **Row 1 (`P1.17`)** | `4` | `5` | `6` | `B` |
| **Row 2 (`P1.18`)** | `7` | `8` | `9` | `C` |
| **Row 3 (`P1.19`)** | `*` (Backspace) | `0` | `#` (Confirm) | `D` |

### Default Laboratory Demo Settings

| Parameter | Value in Code | Location |
| :--- | :--- | :--- |
| **System Startup Password** | `2508` | `smart_gate.c` (`pass1`) |
| **Admin Mode Password** | `1111` | `admin_mode.c` (`pass`) |
| **Authorized Visitor IDs** | `A26BC0` – `A26BC9` (10 IDs) | `entry_mode.c` (`ID_ARRAY`) |
| **Max Active Occupancy** | `10` simultaneous visitors | `entry_mode.c` / `smart_gate.h` (`old[10]`) |
| **UART0 Baud / Framing** | `9600` baud, `8N1` | `smart_gate.h` / `uart.c` |

---

## Sample UART0 Serial Terminal Logs

Connect a PC serial terminal (PuTTY, Tera Term, or HyperTerminal) at **9600 baud, 8 data bits, No parity, 1 stop bit (8N1)**:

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

## Build & Flash Guide (Keil µVision + Flash Magic)

1. **Create / Open Keil µVision Project:**
   - Select device **NXP LPC2148** (`Philips LPC2148`) and include the standard `Startup.s` file.
   - Add all `.c` and `.h` files from `REQUIRED_FILE_FOR_PROJECT_FINAL/REQUIRED_FILE_FOR_PROJECT/` to the Target Source Group.
2. **Configure Target Options:**
   - Set **Target -> Xtal (MHz)** to `12.0` MHz.
   - Under **Output**, enable **Create HEX File**.
3. **Compile & Build:**
   - Press **F7** (Build Target) and verify `0 Error(s)`.
4. **Flash to LPC2148 Board:**
   - Set the board's **ISP** switch/jumper as required, connect UART0/USB-to-Serial, and open **Flash Magic**.
   - Select `LPC2148`, COM port, `9600` baud, `12.000` MHz oscillator, load the compiled `.hex` file, and click **Start**.
   - Switch out of ISP mode and press **RST** to run SmartGate while monitoring UART0 at `9600 8N1`.

---

## Validation Checklist

- [x] Boot banner and system password verification (`2508`) with `*` masking and 30 s lockout on 3 failures
- [x] Live RTC time, weekday, and date display on 16×2 LCD
- [x] Authorized Visitor ID acceptance (`A26BC0`–`A26BC9`) and rejection of unknown IDs
- [x] Duplicate entry blocking (`ALREADY INSIDE`) and empty/unknown exit blocking (`NO MEMBER INSIDE` / `NO_ENTRY_AVAIL`)
- [x] Accurate stay duration calculation (`HH:MM:SS`) including midnight rollover
- [x] `EINT1` (`P0.14`) interrupt triggering password-protected (`1111`) Admin Mode
- [x] Leap-year-aware calendar date, day, and time updates with `old` / `new` RTC UART0 audit logs

---

## Advantages, Limitations & Future Scope

### Advantages
- Standalone operation with immediate local feedback on 16×2 LCD and keypad input.
- Prevents unauthorized access, duplicate entries, and invalid exits.
- Protects RTC configuration behind a hardware interrupt and password authentication.
- Provides timestamped serial audit logs for PC-side record capture.

### Limitations
- Authorized Visitor IDs and passwords are stored as compile-time constants in firmware.
- Active visitor records (`old[10]`) are stored in volatile RAM and cleared on system reset.
- Requires a PC serial connection to archive historical UART0 logs.

### Future Scope
- **External I2C EEPROM (e.g., AT24C256):** Persist authorized IDs, credentials, and visitor logs across power cycles.
- **Dynamic User Management:** Allow administrators to add/remove Visitor IDs and change passwords directly from Admin Mode.
- **Wi-Fi / IoT Integration (ESP8266):** Sync occupancy and logs to a cloud dashboard and support NTP time synchronization.
- **RFID / Biometric Reader:** Replace or pair manual keypad ID entry with contactless RFID cards for faster gate throughput.

---

## Project Documentation

- Full specification and milestone report: [SmartGate - Authorized Visitor Management System with Password-Protected RTC Configuration.pdf](./SmartGate%20-%20Authorized%20Visitor%20Management%20System%20with%20Password-Protected%20RTC%20Configuration.pdf)
