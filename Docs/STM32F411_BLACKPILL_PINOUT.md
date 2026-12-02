# Team Artemis — STM32F411CEU6 (WeAct Black Pill V2.0) Pinout & Port Reference

> [!NOTE]
> This is the **initial working pinout** for the STM32F411CEU6 (WeAct Black Pill V2.0) port. It is subject to change as hardware wiring is finalized. The original STM32F722ZET6 (NUCLEO-F722ZE) pin lock remains unchanged in [HARDWARE_WIRING_PIN_LOCK.md](HARDWARE_WIRING_PIN_LOCK.md).

**Target MCU:** STM32F411CEU6 (WeAct Black Pill V2.0, UFQFPN48, 512 KB Flash, 128 KB SRAM, 25 MHz HSE → 100 MHz SYSCLK)  
**Firmware Project:** `Sender_station/sensor_fusion_transmit_stm32f411/sensor_fusion_transmit`  
**Build Script:** `Scripts/build_stm32f411.ps1` (`arm-none-eabi-gcc`, `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -DSTM32F411xE`)  
**Flash Script:** `Scripts/flash_stm32f411.ps1 -Approve [-Mode SWD|DFU]`

---

## 1. Proposed Pinout Table (WeAct Black Pill V2.0)

| Peripheral / Module | Signal Name | Black Pill Pin | Mode / Alternate Function | Module Wiring | Logic / Power |
|:---|:---|:---:|:---|:---|:---:|
| **BME688 Sensor** | SCL | **PB8** | `I2C1_SCL` (AF4, OD + PU) | BME688 SCL | 3.3V |
| | SDA | **PB9** | `I2C1_SDA` (AF4, OD + PU) | BME688 SDA | 3.3V |
| | VCC / GND | 3V3 / GND | Power Rail | BME688 VCC, CS=3.3V, SDO=GND (`0x76`) | 3.3V |
| **LCD 1602 + PCF8574** | SCL | **PB8** | `I2C1_SCL` (Shared Bus) | PCF8574 SCL | 5V / 3.3V tolerant |
| | SDA | **PB9** | `I2C1_SDA` (Shared Bus) | PCF8574 SDA | 5V / 3.3V tolerant |
| | VCC / GND | **5V** / GND | 5V Rail | PCF8574 VCC (Addr `0x27`) | 5V |
| **NEO-M8N GPS** | MCU TX → GPS RX | **PA2** | `USART2_TX` (AF7, 9600 bps) | GPS Board RX pin | 3.3V |
| | GPS TX → MCU RX | **PA3** | `USART2_RX` (AF7, 9600 bps) | GPS Board TX pin | 3.3V |
| | VCC / GND | 3V3 / GND | Power Rail | GPS VCC / GND | 3.3V |
| **LD2412 Radar** | MCU TX → Radar RX | **PB6** | `USART1_TX` (AF7, 115200 bps) | Radar RX pin | 3.3V |
| | Radar TX → MCU RX | **PB7** | `USART1_RX` (AF7, 115200 bps) | Radar TX pin | 3.3V |
| | VCC / GND | **5V** / GND | 5V Rail | Radar VCC (5V or 3.3V per module variant) | 5V |
| **SX1262 LoRa Radio** | SCK | **PA5** | `SPI1_SCK` (AF5, 6.25 MHz) | SX1262 SCK | 3.3V |
| | MISO | **PA6** | `SPI1_MISO` (AF5) | SX1262 MISO | 3.3V |
| | MOSI | **PA7** | `SPI1_MOSI` (AF5) | SX1262 MOSI | 3.3V |
| | NSS / CS | **PA4** | GPIO Output PP | SX1262 NSS / CS | 3.3V |
| | RESET | **PB0** | GPIO Output PP | SX1262 NRESET | 3.3V |
| | BUSY | **PB1** | GPIO Input | SX1262 BUSY | 3.3V |
| | DIO1 (IRQ) | **PB10** | GPIO EXTI10 (Rising) | SX1262 DIO1 | 3.3V |
| | RXEN | **PB12** | GPIO Output PP | SX1262 RXEN | 3.3V |
| | TXEN | **PB13** | GPIO Output PP | SX1262 TXEN | 3.3V |
| | VCC / GND | 3V3 / GND | Power Rail | SX1262 VCC & GND | 3.3V |
| **Debug Console** | TX | **PA11** | `USART6_TX` (AF8, 115200 bps) | External USB-UART RX | 3.3V |
| | RX | **PA12** | `USART6_RX` (AF8, 115200 bps) | External USB-UART TX | 3.3V |
| | | | | | |
| | | | | | |
| **⚠️ USB / USART6 Conflict** | PA11/PA12 | Shared with `USB_OTG_FS` (D−/D+) | Cannot use USB CDC and USART6 debug simultaneously | Choose one: | |
| | | | | • USART6 debug on PA11/PA12 (current) — lose USB CDC | |
| | | | | • USB CDC debug — free USART6, reconfigure SYSCLK to 96 MHz | |
| **Onboard Peripherals** | User LED | **PC13** | GPIO Output PP (Active Low) | Blue LED on Black Pill | — |
| | KEY Button | **PA0** | GPIO Input (Pull-Up) | User button on Black Pill | — |
| | SWD Debug | **PA13 / PA14** | `SYS_JTMS-SWDIO` / `SYS_JTCK-SWCLK` | 4-pin SWD header | 3.3V |

---

## 2. Key Architectural Differences vs. NUCLEO-F722ZE

1. **USART Remapping (No `UART5` / `USART3` on F411):**
   - STM32F411CEU6 has 3 USARTs (`USART1`, `USART2`, `USART6`).
   - LD2412 radar moved from `UART5` (`PC12`/`PD2`) to `USART1` (`PB6`/`PB7`).
   - Debug `printf` console moved from `USART3` (`PD8`/`PD9`) to `USART6` (`PA11`/`PA12`).
   - **⚠️ Critical:** On UFQFPN48, `PA11`/`PA12` are shared with `USB_OTG_FS` (`DM`/`DP`). You cannot use USB CDC and USART6 debug simultaneously.
     - **Current choice:** USART6 debug on PA11/PA12 — USB CDC is unavailable after flashing. Use an external USB-UART adapter on PA11/PA12 for debug output.
     - **Alternative:** Switch debug to USB CDC — free USART6, reconfigure SYSCLK to 96 MHz (48 MHz PLLQ) for USB, and route `__io_putchar` through the USB CDC interface instead of `huart6`.
2. **No Hardware UART TX/RX Pin Swap on F4xx:**
   - STM32F411 USARTs do not support `UART_ADVFEATURE_SWAP_INIT`. Radar auto-negotiation in `app.c` cycles baud rates (`256000` / `115200`) on `PB6`/`PB7` without pin swapping.
3. **SX1262 Control Pins Moved to Port B:**
   - `PE*` and `PF*` ports do not exist on the 48-pin F411; control signals are grouped on `PB0`, `PB1`, `PB10`, `PB12`, `PB13` (avoiding `PB2` = `BOOT1` and `PB3`/`PB4` = JTAG/SWO).
4. **Clock Tree:**
   - Black Pill V2.0 uses a **25 MHz HSE** crystal (`RCC_HSE_ON`, `PLLM=25`, `PLLN=200`, `PLLP=2` → `100 MHz` SYSCLK, `50 MHz` APB1, `100 MHz` APB2).
5. **Bosch BSEC Library (`libalgobsec.a`):**
   - Verified via `arm-none-eabi-readelf -A`: the existing `Core/Lib/bsec/libalgobsec.a` is compiled for `7E-M` / `VFPv4-D16` / `SP only` (`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`), which is directly compatible with STM32F411CEU6 Cortex-M4F.
