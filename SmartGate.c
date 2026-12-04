#include <stdint.h>

#define REG32(address) (*(volatile uint32_t *)(address))

#define PINSEL0 REG32(0xE002C000)
#define PINSEL1 REG32(0xE002C004)
#define EXTMODE REG32(0xE01FC148)
#define EXTPOLAR REG32(0xE01FC14C)
#define EXTINT REG32(0xE01FC140)
#define VICIntSelect REG32(0xFFFFF00C)
#define VICIntEnable REG32(0xFFFFF010)
#define VICVectAddr REG32(0xFFFFF030)
#define VICVectAddr0 REG32(0xFFFFF100)
#define VICVectCntl0 REG32(0xFFFFF200)

#define FIO0DIR REG32(0x3FFFC000)
#define FIO0PIN REG32(0x3FFFC014)
#define FIO0SET REG32(0x3FFFC018)
#define FIO0CLR REG32(0x3FFFC01C)
#define FIO1DIR REG32(0x3FFFC020)
#define FIO1PIN REG32(0x3FFFC034)
#define FIO1SET REG32(0x3FFFC038)
#define FIO1CLR REG32(0x3FFFC03C)

#define UART0_BASE 0xE000C000UL
#define U0RBR_THR_DLL REG32(UART0_BASE + 0x00)
#define U0DLM_IER REG32(UART0_BASE + 0x04)
#define U0FCR REG32(UART0_BASE + 0x08)
#define U0LCR REG32(UART0_BASE + 0x0C)
#define U0LSR REG32(UART0_BASE + 0x14)
#define U0FDR REG32(UART0_BASE + 0x28)

#define RTC_BASE 0xE0024000UL
#define RTC_CCR REG32(RTC_BASE + 0x08)
#define RTC_SEC REG32(RTC_BASE + 0x20)
#define RTC_MIN REG32(RTC_BASE + 0x24)
#define RTC_HOUR REG32(RTC_BASE + 0x28)
#define RTC_DOM REG32(RTC_BASE + 0x2C)
#define RTC_MONTH REG32(RTC_BASE + 0x38)
#define RTC_YEAR REG32(RTC_BASE + 0x3C)
#define RTC_PREINT REG32(RTC_BASE + 0x80)
#define RTC_PREFRAC REG32(RTC_BASE + 0x84)

#define LCD_DATA_MASK 0x00FF0000UL
#define LCD_RS (1UL << 24)
#define LCD_EN (1UL << 25)
#define ROW_MASK (0xFUL << 4)
#define COL_MASK (0xFUL << 8)
#define SESSION_COUNT 8
#define AUTH_COUNT 4

#if defined(__CC_ARM)
#define IRQ_HANDLER __irq
#elif defined(__GNUC__)
#define IRQ_HANDLER __attribute__((interrupt("IRQ")))
#else
#define IRQ_HANDLER
#endif

typedef struct {
    char id[5];
    uint32_t entered;
    uint8_t active;
} VisitorSession;

static const char *const authorized_ids[AUTH_COUNT] = {
    "1001", "2002", "3141", "4242"
};
static const char admin_pin[] = "7391";
static VisitorSession sessions[SESSION_COUNT];
static volatile uint32_t rtc_config_requested;
static const char keypad_map[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static void delay(volatile uint32_t count)
{
    while (count != 0U) {
        count--;
    }
}

static void uart_putc(char value)
{
    while ((U0LSR & (1UL << 5)) == 0U) {
    }
    U0RBR_THR_DLL = (uint32_t)value;
}

static void uart_text(const char *text)
{
    while (*text != '\0') {
        uart_putc(*text++);
    }
}

static void uart_u32(uint32_t value)
{
    char digits[10];
    uint32_t count = 0U;

    if (value == 0U) {
        uart_putc('0');
        return;
    }
    while (value != 0U) {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    }
    while (count != 0U) {
        uart_putc(digits[--count]);
    }
}

static void uart_init(void)
{
    PINSEL0 = (PINSEL0 & ~0xFUL) | 0x5UL;
    U0LCR = 0x83UL;
    U0DLM_IER = 0U;
    U0RBR_THR_DLL = 97U;
    U0FDR = 0x10UL;
    U0LCR = 0x03UL;
    U0FCR = 0x07UL;
}

static void lcd_write(uint8_t value, uint8_t is_data)
{
    FIO1CLR = LCD_DATA_MASK | LCD_RS | LCD_EN;
    FIO1SET = ((uint32_t)value << 16);
    if (is_data != 0U) {
        FIO1SET = LCD_RS;
    }
    FIO1SET = LCD_EN;
    delay(1000U);
    FIO1CLR = LCD_EN;
    delay(5000U);
}

static void lcd_command(uint8_t command)
{
    lcd_write(command, 0U);
}

static void lcd_putc(char value)
{
    lcd_write((uint8_t)value, 1U);
}

static void lcd_text(const char *text)
{
    while (*text != '\0') {
        lcd_putc(*text++);
    }
}

static void lcd_clear(void)
{
    lcd_command(0x01U);
    delay(30000U);
}

static void lcd_goto(uint8_t row, uint8_t column)
{
    lcd_command((uint8_t)((row == 0U ? 0x80U : 0xC0U) + column));
}

static void lcd_put2(uint32_t value)
{
    lcd_putc((char)('0' + ((value / 10U) % 10U)));
    lcd_putc((char)('0' + (value % 10U)));
}

static void lcd_init(void)
{
    FIO1DIR |= LCD_DATA_MASK | LCD_RS | LCD_EN;
    delay(200000U);
    lcd_command(0x38U);
    lcd_command(0x0CU);
    lcd_command(0x06U);
    lcd_clear();
}

static char keypad_getkey(void)
{
    static const uint32_t row_bits[4] = {
        1UL << 4, 1UL << 5, 1UL << 6, 1UL << 7
    };
    uint32_t row;
    uint32_t column;

    for (row = 0U; row < 4U; row++) {
        FIO0SET = ROW_MASK;
        FIO0CLR = row_bits[row];
        delay(3000U);
        if ((FIO0PIN & COL_MASK) != COL_MASK) {
            for (column = 0U; column < 4U; column++) {
                if ((FIO0PIN & (1UL << (column + 8U))) == 0U) {
                    char key = keypad_map[row][column];
                    delay(20000U);
                    while ((FIO0PIN & COL_MASK) != COL_MASK) {
                    }
                    return key;
                }
            }
        }
    }
    return '\0';
}

static void keypad_init(void)
{
    PINSEL0 &= ~0x00FFFF00UL;
    FIO0DIR = (FIO0DIR | ROW_MASK) & ~COL_MASK;
    FIO0SET = ROW_MASK;
}

static uint32_t is_leap_year(uint32_t year)
{
    return (((year % 4U) == 0U) && ((year % 100U) != 0U)) ||
           ((year % 400U) == 0U);
}

static uint32_t days_in_month(uint32_t month, uint32_t year)
{
    static const uint8_t month_days[12] = {
        31U, 28U, 31U, 30U, 31U, 30U,
        31U, 31U, 30U, 31U, 30U, 31U
    };

    if (month == 2U && is_leap_year(year) != 0U) {
        return 29U;
    }
    return month_days[month - 1U];
}

static uint32_t rtc_seconds(void)
{
    uint32_t year = 2000U + RTC_YEAR;
    uint32_t month = RTC_MONTH;
    uint32_t day = RTC_DOM;
    uint32_t seconds = 0U;
    uint32_t current;

    for (current = 2000U; current < year; current++) {
        seconds += (is_leap_year(current) != 0U ? 366U : 365U) * 86400U;
    }
    for (current = 1U; current < month; current++) {
        seconds += days_in_month(current, year) * 86400U;
    }
    seconds += (day - 1U) * 86400U;
    seconds += RTC_HOUR * 3600U + RTC_MIN * 60U + RTC_SEC;
    return seconds;
}

static void rtc_init(void)
{
    RTC_CCR = 0U;
    RTC_PREINT = 456U;
    RTC_PREFRAC = 25024U;
    if (RTC_YEAR == 0U || RTC_MONTH == 0U || RTC_DOM == 0U) {
        RTC_SEC = 0U;
        RTC_MIN = 0U;
        RTC_HOUR = 0U;
        RTC_DOM = 1U;
        RTC_MONTH = 1U;
        RTC_YEAR = 26U;
    }
    RTC_CCR = 1U;
}

static void rtc_show(void)
{
    lcd_goto(0U, 0U);
    lcd_text("Time ");
    lcd_put2(RTC_HOUR);
    lcd_putc(':');
    lcd_put2(RTC_MIN);
    lcd_putc(':');
    lcd_put2(RTC_SEC);
}

static void rtc_uart_timestamp(void)
{
    uart_putc('2');
    uart_putc('0');
    uart_u32(RTC_YEAR);
    uart_putc('-');
    if (RTC_MONTH < 10U) uart_putc('0');
    uart_u32(RTC_MONTH);
    uart_putc('-');
    if (RTC_DOM < 10U) uart_putc('0');
    uart_u32(RTC_DOM);
    uart_putc(' ');
    if (RTC_HOUR < 10U) uart_putc('0');
    uart_u32(RTC_HOUR);
    uart_putc(':');
    if (RTC_MIN < 10U) uart_putc('0');
    uart_u32(RTC_MIN);
    uart_putc(':');
    if (RTC_SEC < 10U) uart_putc('0');
    uart_u32(RTC_SEC);
}

static void uart_duration(uint32_t seconds)
{
    uint32_t hours = seconds / 3600U;
    uint32_t minutes = (seconds / 60U) % 60U;
    uint32_t remaining = seconds % 60U;

    uart_u32(hours);
    uart_putc(':');
    if (minutes < 10U) uart_putc('0');
    uart_u32(minutes);
    uart_putc(':');
    if (remaining < 10U) uart_putc('0');
    uart_u32(remaining);
}

static uint32_t read_digits(char *buffer, uint32_t required)
{
    uint32_t count = 0U;

    while (count < required) {
        char key = keypad_getkey();
        if (key >= '0' && key <= '9') {
            buffer[count++] = key;
            lcd_putc(key);
        } else if (key == '*' && count != 0U) {
            count--;
            lcd_goto(1U, (uint8_t)count);
            lcd_putc(' ');
            lcd_goto(1U, (uint8_t)count);
        }
    }
    buffer[count] = '\0';
    return count;
}

static uint32_t parse_digits(const char *digits, uint32_t length)
{
    uint32_t value = 0U;
    uint32_t index;

    for (index = 0U; index < length; index++) {
        value = value * 10U + (uint32_t)(digits[index] - '0');
    }
    return value;
}

static uint32_t configure_rtc(void)
{
    char input[11];
    uint32_t year;
    uint32_t month;
    uint32_t day;
    uint32_t hour;
    uint32_t minute;
    uint32_t old_ccr;

    lcd_clear();
    lcd_text("Admin PIN:");
    lcd_goto(1U, 0U);
    read_digits(input, 4U);
    input[4] = '\0';
    if (input[0] != admin_pin[0] || input[1] != admin_pin[1] ||
        input[2] != admin_pin[2] || input[3] != admin_pin[3]) {
        lcd_clear();
        lcd_text("Access denied");
        uart_text("RTC config denied\r\n");
        delay(1000000U);
        return 0U;
    }

    lcd_clear();
    lcd_text("YYMMDDHHMM:");
    lcd_goto(1U, 0U);
    read_digits(input, 10U);
    year = parse_digits(input, 2U);
    month = parse_digits(input + 2, 2U);
    day = parse_digits(input + 4, 2U);
    hour = parse_digits(input + 6, 2U);
    minute = parse_digits(input + 8, 2U);
    if (month < 1U || month > 12U || day < 1U ||
        day > days_in_month(month, 2000U + year) ||
        hour > 23U || minute > 59U) {
        lcd_clear();
        lcd_text("Invalid date/time");
        delay(1000000U);
        return 0U;
    }

    old_ccr = RTC_CCR;
    RTC_CCR = old_ccr & ~1UL;
    RTC_YEAR = year;
    RTC_MONTH = month;
    RTC_DOM = day;
    RTC_HOUR = hour;
    RTC_MIN = minute;
    RTC_SEC = 0U;
    RTC_CCR = old_ccr | 1UL;
    lcd_clear();
    lcd_text("Clock updated");
    uart_text("RTC configured ");
    rtc_uart_timestamp();
    uart_text("\r\n");
    delay(1000000U);
    return 1U;
}

static int32_t authorized_index(const char *id)
{
    uint32_t index;

    for (index = 0U; index < AUTH_COUNT; index++) {
        if (id[0] == authorized_ids[index][0] &&
            id[1] == authorized_ids[index][1] &&
            id[2] == authorized_ids[index][2] &&
            id[3] == authorized_ids[index][3]) {
            return (int32_t)index;
        }
    }
    return -1;
}

static int32_t session_index(const char *id)
{
    uint32_t index;

    for (index = 0U; index < SESSION_COUNT; index++) {
        if (sessions[index].active != 0U &&
            sessions[index].id[0] == id[0] &&
            sessions[index].id[1] == id[1] &&
            sessions[index].id[2] == id[2] &&
            sessions[index].id[3] == id[3]) {
            return (int32_t)index;
        }
    }
    return -1;
}

static int32_t empty_session_index(void)
{
    uint32_t index;

    for (index = 0U; index < SESSION_COUNT; index++) {
        if (sessions[index].active == 0U) {
            return (int32_t)index;
        }
    }
    return -1;
}

static void audit_event(const char *event, const char *id)
{
    uart_text(event);
    uart_text(" ID=");
    uart_text(id);
    uart_text(" ");
    rtc_uart_timestamp();
    uart_text("\r\n");
}

static void process_id(const char *id)
{
    int32_t session;
    uint32_t elapsed;

    if (authorized_index(id) < 0) {
        lcd_clear();
        lcd_text("Access denied");
        lcd_goto(1U, 0U);
        lcd_text("ID ");
        lcd_text(id);
        audit_event("DENIED", id);
        delay(1000000U);
        return;
    }

    session = session_index(id);
    if (session >= 0) {
        elapsed = rtc_seconds() - sessions[session].entered;
        sessions[session].active = 0U;
        lcd_clear();
        lcd_text("Exit recorded");
        lcd_goto(1U, 0U);
        lcd_text("Stay ");
        lcd_put2(elapsed / 3600U);
        lcd_putc(':');
        lcd_put2((elapsed / 60U) % 60U);
        audit_event("EXIT", id);
        uart_text("Stay duration=");
        uart_duration(elapsed);
        uart_text("\r\n");
        delay(1500000U);
        return;
    }

    session = empty_session_index();
    if (session < 0) {
        lcd_clear();
        lcd_text("No free session");
        audit_event("DENIED-FULL", id);
        delay(1000000U);
        return;
    }
    sessions[session].id[0] = id[0];
    sessions[session].id[1] = id[1];
    sessions[session].id[2] = id[2];
    sessions[session].id[3] = id[3];
    sessions[session].id[4] = '\0';
    sessions[session].entered = rtc_seconds();
    sessions[session].active = 1U;
    lcd_clear();
    lcd_text("Welcome ");
    lcd_text(id);
    audit_event("ENTRY", id);
    delay(1000000U);
}

static void handle_keypad(void)
{
    static char id[5];
    static uint32_t count;
    uint32_t index;
    char key = keypad_getkey();

    if (key >= '0' && key <= '9' && count < 4U) {
        id[count++] = key;
        lcd_goto(1U, 0U);
        lcd_text("                ");
        lcd_goto(1U, 0U);
        lcd_text("ID: ");
        for (index = 0U; index < count; index++) {
            lcd_putc(id[index]);
        }
    } else if (key == '*' && count != 0U) {
        count = 0U;
        lcd_goto(1U, 0U);
        lcd_text("                ");
        lcd_goto(1U, 0U);
        lcd_text("Enter ID:");
    } else if (key == '#' && count == 4U) {
        id[4] = '\0';
        process_id(id);
        count = 0U;
        lcd_clear();
        lcd_goto(1U, 0U);
        lcd_text("Enter ID:");
    }
}

IRQ_HANDLER void EINT1_IRQHandler(void);

static void eint1_init(void)
{
    PINSEL0 = (PINSEL0 & ~(3UL << 28)) | (2UL << 28);
    EXTMODE |= 2UL;
    EXTPOLAR |= 2UL;
    EXTINT = 2UL;
    VICIntSelect &= ~(1UL << 15);
    VICVectAddr0 = (uint32_t)EINT1_IRQHandler;
    VICVectCntl0 = 0x20UL | 15UL;
    VICIntEnable = 1UL << 15;
}

IRQ_HANDLER void EINT1_IRQHandler(void)
{
    rtc_config_requested = 1U;
    EXTINT = 2UL;
    VICVectAddr = 0U;
}

int main(void)
{
    uart_init();
    keypad_init();
    lcd_init();
    rtc_init();
    eint1_init();
    uart_text("SmartGate ready\r\n");
    lcd_goto(1U, 0U);
    lcd_text("Enter ID:");

    for (;;) {
        if (rtc_config_requested != 0U) {
            rtc_config_requested = 0U;
            configure_rtc();
            lcd_clear();
            lcd_goto(1U, 0U);
            lcd_text("Enter ID:");
        } else {
            rtc_show();
            handle_keypad();
        }
    }
}
