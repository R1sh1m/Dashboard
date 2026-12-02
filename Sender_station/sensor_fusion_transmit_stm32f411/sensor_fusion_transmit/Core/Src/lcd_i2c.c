/* HD44780 16x2 via PCF8574/PCF8574A backpack (4-bit mode)
 * Uses Arduino LiquidCrystal_I2C algorithm & timings
 */
#include "lcd_i2c.h"
#include "main.h"
#include "app_config.h"
#include <string.h>
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;

/* PCF8574 output bit masks */
#define RS  0x01u   /* P0 - register select        */
#define RW  0x02u   /* P1 - read/write (always 0)  */
#define EN  0x04u   /* P2 - enable strobe          */
#define BL  0x08u   /* P3 - backlight              */

static int                 ok        = 0;
static uint8_t             lcd_addr8 = (0x27u << 1); /* default 0x27 */
static I2C_HandleTypeDef  *lcd_hi2c  = &hi2c1;
static uint8_t             lcd_bl    = BL;

/* ── I2C1 bus recovery (9 SCL clocks + SWRST) for STM32F4 I2C v1 ────────── */
static void i2c1_bus_recover(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef g = {0};
    HAL_I2C_DeInit(hi2c);

    __HAL_RCC_GPIOB_CLK_ENABLE();
    g.Pin   = GPIO_PIN_8 | GPIO_PIN_9;
    g.Mode  = GPIO_MODE_OUTPUT_OD;
    g.Pull  = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &g);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);
    for (int i = 0; i < 9; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
        for (volatile int d = 0; d < 200; d++) {}
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
        for (volatile int d = 0; d < 200; d++) {}
    }

    SET_BIT(hi2c->Instance->CR1, I2C_CR1_SWRST);
    CLEAR_BIT(hi2c->Instance->CR1, I2C_CR1_SWRST);
    HAL_I2C_Init(hi2c);
}

/* ── Low-level expander write (matches Arduino LiquidCrystal_I2C) ───────── */
static HAL_StatusTypeDef expander_write(uint8_t data)
{
    if (lcd_hi2c == NULL) return HAL_ERROR;
    uint8_t b = (uint8_t)(data | lcd_bl);
    HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(lcd_hi2c, lcd_addr8, &b, 1, 25);
    if (st != HAL_OK) {
        i2c1_bus_recover(lcd_hi2c);
        st = HAL_I2C_Master_Transmit(lcd_hi2c, lcd_addr8, &b, 1, 25);
        if (st != HAL_OK) {
            ok = 0;
        }
    }
    return st;
}

/* ── Pulse enable (matches Arduino pulseEnable) ─────────────────────────── */
static HAL_StatusTypeDef pulse_enable(uint8_t data)
{
    HAL_StatusTypeDef st = expander_write((uint8_t)(data | EN));
    if (st != HAL_OK) return st;
    /* At 50 kHz I2C, each byte transfer takes ~200 us (>450 ns pulse & >37 us exec) */
    st = expander_write((uint8_t)(data & ~EN));
    return st;
}

/* ── Write 4 bits (matches Arduino write4bits) ──────────────────────────── */
static HAL_StatusTypeDef write4bits(uint8_t value)
{
    HAL_StatusTypeDef st = expander_write(value);
    if (st != HAL_OK) return st;
    return pulse_enable(value);
}

/* ── Send command or data (matches Arduino send) ─────────────────────────── */
static HAL_StatusTypeDef send(uint8_t value, uint8_t mode)
{
    uint8_t highnib = (uint8_t)(value & 0xF0u);
    uint8_t lownib  = (uint8_t)((value << 4) & 0xF0u);
    HAL_StatusTypeDef st = write4bits((uint8_t)(highnib | mode));
    if (st != HAL_OK) return st;
    return write4bits((uint8_t)(lownib  | mode));
}

/* ── Try initializing on a specific 7-bit address on a given bus ──────────
 * Retries up to LCD_PROBE_RETRIES times with short delays so a slow-to-power-up
 * LCD or momentary I2C glitch doesn't cause a false negative. */
#define LCD_PROBE_RETRIES 3u
#define LCD_PROBE_DELAY_MS 10u

static int try_init_addr(I2C_HandleTypeDef *hi2c, uint8_t addr7)
{
    uint8_t a8 = (uint8_t)(addr7 << 1);
    uint8_t test_byte = BL;

    for (uint32_t attempt = 0; attempt < LCD_PROBE_RETRIES; attempt++) {
        /* 1. Try sending 1 byte (backlight ON) */
        HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(hi2c, a8, &test_byte, 1, 30);
        uint32_t err = hi2c->ErrorCode;

        printf("  Probe 0x%02X attempt %lu: Transmit=%d (err=0x%lX)\r\n", addr7, (unsigned long)(attempt + 1), st, (unsigned long)err);

        if (st == HAL_OK) {
            printf("  >>> SUCCESS! PCF8574 ACked at 0x%02X! <<<\r\n", addr7);
            lcd_addr8 = a8;
            lcd_hi2c  = hi2c;
            ok        = 1;
            lcd_bl    = BL;

            /* Arduino LiquidCrystal_I2C initialization sequence (HD44780 datasheet page 45-46) */
            HAL_Delay(50); /* wait for power to stabilize */

            /* Reset expander and turn backlight on */
            expander_write(lcd_bl);
            HAL_Delay(100);

            /* 3x 0x03 to force 8-bit reset, then 0x02 to switch to 4-bit mode */
            write4bits(0x30);
            HAL_Delay(5);   /* wait > 4.1ms */
            write4bits(0x30);
            HAL_Delay(5);   /* wait > 4.1ms */
            write4bits(0x30);
            HAL_Delay(2);   /* wait > 100us */
            write4bits(0x20);  /* 4-bit mode */
            HAL_Delay(2);

            /* Function set: 2 lines, 5x8 font */
            send(0x28, 0);
            HAL_Delay(2);

            /* Display control: display off */
            send(0x08, 0);
            HAL_Delay(2);

            /* Clear display */
            send(0x01, 0);
            HAL_Delay(5);

            /* Entry mode set: increment cursor, no shift */
            send(0x06, 0);
            HAL_Delay(2);

            /* Display control: display ON, cursor OFF, blink OFF */
            send(0x0C, 0);
            HAL_Delay(2);

            return 1;
        }

        /* Delay before retry (skip delay on last attempt) */
        if (attempt + 1 < LCD_PROBE_RETRIES) {
            HAL_Delay(LCD_PROBE_DELAY_MS);
        }
    }

    return 0; /* No ACK after all retries */
}

/* ════════════════════════════════════════════════════════════════════════════
 * lcd_init()
 * ════════════════════════════════════════════════════════════════════════════ */
int lcd_init(void)
{
    ok = 0;
    int found_any = 0;
    uint32_t scan_start = HAL_GetTick();
    uint32_t scan_budget_ms = 800u;   /* bound full bus scan so boot never hangs */

    /* I2C buses to scan in priority order. I2C1 on PB8/PB9. */
    I2C_HandleTypeDef *buses[] = { &hi2c1 };
    const char *bus_names[] = { "I2C1 (PB8/PB9)" };
    int num_buses = (int)(sizeof(buses) / sizeof(buses[0]));

    /* 1. Probe the configured LCD address (per app_config.h) then standard 0x27
     *    on each bus, in priority order. Stops at first successful init. */
    for (int b = 0; b < num_buses; b++) {
        I2C_HandleTypeDef *hi2c = buses[b];
        const char *bus_name = bus_names[b];

        printf("\r\n=== Probing LCD at configured address 0x%02X (%s) ===\r\n", LCD_I2C_ADDR, bus_name);
        if (try_init_addr(hi2c, LCD_I2C_ADDR)) {
            printf("=== LCD INITIALIZED AT 0x%02X on %s! ===\r\n", LCD_I2C_ADDR, bus_name);
            return 0;
        }
        if (0x27u != LCD_I2C_ADDR) {
            printf("\r\n=== Probing LCD at standard address 0x27 (%s) ===\r\n", bus_name);
            if (try_init_addr(hi2c, 0x27u)) {
                printf("=== LCD INITIALIZED AT 0x27 on %s! ===\r\n", bus_name);
                return 0;
            }
        }
    }

    /* 2. Full bus scan for remaining devices on all buses (BME688 at 0x76/0x77,
     *    plus any other LCD in 0x20-0x3F). Skip already-probed addrs on I2C1.
     *    Bounded by scan_budget_ms so headless boot never hangs. */
    for (int b = 0; b < num_buses; b++) {
        /* Stop scanning if we've used our time budget */
        if ((int32_t)(HAL_GetTick() - scan_start) >= (int32_t)scan_budget_ms) {
            printf("\r\n=== %s Full Bus Scan SKIPPED (time budget expired) ===\r\n", bus_names[b]);
            break;
        }
        I2C_HandleTypeDef *hi2c = buses[b];
        const char *bus_name = bus_names[b];

        printf("\r\n=== %s Full Bus Scan (all 127 addresses) ===\r\n", bus_name);
        for (uint8_t a = 1; a < 127; a++) {
            /* Abort if time budget expired mid-scan */
            if ((int32_t)(HAL_GetTick() - scan_start) >= (int32_t)scan_budget_ms) {
                printf("\r\n=== %s Full Bus Scan ABORTED (time budget expired at 0x%02X) ===\r\n", bus_name, a);
                break;
            }
            /* Skip already-probed addresses on I2C1 only */
            if (b == 0 && (a == LCD_I2C_ADDR || a == 0x27u)) continue;
            uint8_t a8 = (uint8_t)(a << 1);
            uint8_t test_b = BL;
            HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(hi2c, a8, &test_b, 1, 20);
            if (st == HAL_OK) {
                printf("  >>> ACK AT ADDRESS 0x%02X! ", a);
                if (a == 0x76 || a == 0x77) {
                    printf("[BME688]\r\n");
                } else if (a >= 0x20 && a <= 0x3F) {
                    printf("[POSSIBLE LCD!]\r\n");
                    if (try_init_addr(hi2c, a)) {
                        printf("=== LCD INITIALIZED AT 0x%02X on %s! ===\r\n", a, bus_name);
                        return 0;
                    }
                } else {
                    printf("[device]\r\n");
                }
                found_any = 1;
            }
        }
    }

    if (!found_any) {
        printf("  (No devices ACKed on any bus)\r\n");
    }

    /* 3. Single-line diagnostic when no LCD was found in 0x20-0x3F.
     *    Does NOT block the main loop: lcd_init returns -1 and app_loop
     *    retries lcd_init every 1500 ms while g_lcd_ok == 0. */
    if (!ok) {
        printf("[LCD] Scanner: No device detected at 0x20-0x27 or 0x38-0x3F. Continuing headless.\r\n");
    }

    return -1;
}

/* ── Public API ─────────────────────────────────────────────────────────── */

int lcd_reinit(void)
{
    if (lcd_hi2c == NULL) return -1;
    ok = 1;
    lcd_bl = BL;

    /* Arduino LiquidCrystal_I2C initialization sequence (HD44780 datasheet page 45-46) */
    HAL_Delay(10);

    /* Reset expander and turn backlight on */
    if (expander_write(lcd_bl) != HAL_OK) {
        ok = 0;
        return -1;
    }
    HAL_Delay(20);

    /* 3x 0x03 to force 8-bit reset, then 0x02 to switch to 4-bit mode */
    if (write4bits(0x30) != HAL_OK) { ok = 0; return -1; }
    HAL_Delay(5);   /* wait > 4.1ms */
    if (write4bits(0x30) != HAL_OK) { ok = 0; return -1; }
    HAL_Delay(5);   /* wait > 4.1ms */
    if (write4bits(0x30) != HAL_OK) { ok = 0; return -1; }
    HAL_Delay(2);   /* wait > 100us */
    if (write4bits(0x20) != HAL_OK) { ok = 0; return -1; } /* 4-bit mode */
    HAL_Delay(2);

    /* Function set: 2 lines, 5x8 font */
    send(0x28, 0);
    HAL_Delay(2);

    /* Display control: display off */
    send(0x08, 0);
    HAL_Delay(2);

    /* Clear display */
    send(0x01, 0);
    HAL_Delay(5);

    /* Entry mode set: increment cursor, no shift */
    send(0x06, 0);
    HAL_Delay(2);

    /* Display control: display ON, cursor OFF, blink OFF */
    send(0x0C, 0);
    HAL_Delay(2);

    return ok ? 0 : -1;
}

void lcd_clear(void)
{
    if (!ok) return;
    send(0x01, 0);
    HAL_Delay(3);
}

void lcd_cursor(int row, int col)
{
    if (!ok) return;
    uint8_t addr = (uint8_t)((row ? 0x40 : 0x00) + (col & 0x0F));
    send((uint8_t)(0x80 | addr), 0);
    HAL_Delay(1);
}

void lcd_backlight(int on)
{
    lcd_bl = on ? BL : 0;
    if (!ok || lcd_hi2c == NULL) return;
    expander_write(0);
}

int lcd_print(int row, const char *s)
{
    if (!ok) return -1;
    if (send((uint8_t)(0x80 | (row ? 0x40 : 0x00)), 0) != HAL_OK) {
        ok = 0;
        return -1;
    }
    HAL_Delay(1);
    for (int i = 0; i < 16; i++) {
        if (send(*s ? (uint8_t)*s++ : (uint8_t)' ', RS) != HAL_OK) {
            ok = 0;
            return -1;
        }
    }
    return 0;
}
