# Team Artemis — STM32F411CEU6 (WeAct Black Pill V2.0) Pinout & Port Reference

> [!NOTE]
> This is the **initial working pinout** for the STM32F411CEU6 (WeAct Black Pill V2.0) port. It is subject to change as hardware wiring is finalized. The original STM32F722ZET6 (NUCLEO-F722ZE) pin lock remains unchanged in [HARDWARE_WIRING_PIN_LOCK.md](HARDWARE_WIRING_PIN_LOCK.md).

**Target MCU:** STM32F411CEU6 (WeAct Black Pill V2.0, UFQFPN48, 512 KB Flash, 128 KB SRAM, 25 MHz HSE → 96 MHz SYSCLK in `USB_CDC` mode / 100 MHz SYSCLK in `USART6` mode)  
**Firmware Project:** `Sender_station/sensor_fusion_transmit_stm32f411/sensor_fusion_transmit`  
**Build Script:** `Scripts/build_stm32f411.ps1 [-DebugConsole USB_CDC|USART6]` (`arm-none-eabi-gcc`, `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -DSTM32F411xE`)  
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
| **⚠️ USB / USART6 Conflict** | PA11/PA12 | Shared with `USB_OTG_FS` (D−/D+) | Cannot use USB CDC and USART6 debug simultaneously | Selectable at build time via `-DebugConsole`: | |
| | | | | • `USB_CDC` (default): USB OTG FS VCP @ 96 MHz SYSCLK (`-DDEBUG_CONSOLE_USB_CDC=1`) | |
| | | | | • `USART6`: 115200 bps UART @ 100 MHz SYSCLK (`-DDEBUG_CONSOLE_USB_CDC=0`) | |
| **Onboard Peripherals** | User LED | **PC13** | GPIO Output PP (Active Low) | Blue LED on Black Pill | — |
| | KEY Button | **PA0** | GPIO Input (Pull-Up) | User button on Black Pill | — |
| | SWD Debug | **PA13 / PA14** | `SYS_JTMS-SWDIO` / `SYS_JTCK-SWCLK` | 4-pin SWD header | 3.3V |

---

## 2. Physical Header Quick-Reference (Top View, USB-C at Top)

```
                 ┌────────────[ USB-C ]────────────┐
  [GND]   B12 ●  │ PB12 (SX1262 RXEN)       5V ○ │  5V  → LCD VCC, LD2412 VCC
  [GND]   B13 ●  │ PB13 (SX1262 TXEN)      GND ○ │  GND → Common Ground
  [GND]   B14 ●  │ PB14 (free)             3V3 ○ │  3V3 → BME688, GPS, SX1262
  [GND]   B15 ●  │ PB15 (free)             B10 ○ │  PB10 → SX1262 DIO1 (IRQ)
  [KEY]   A8  ●  │ PA8  (free)             B2  ○ │  PB2  (BOOT1 - keep free)
          A9  ●  │ PA9  (free)             B1  ○ │  PB1  → SX1262 BUSY
          A10 ●  │ PA10 (free)             B0  ○ │  PB0  → SX1262 NRESET
  [USB-]  A11 ●  │ PA11 (USB_DM / TX6)     A7  ○ │  PA7  → SX1262 MOSI (SPI1)
  [USB+]  A12 ●  │ PA12 (USB_DP / RX6)     A6  ○ │  PA6  → SX1262 MISO (SPI1)
          A15 ●  │ PA15 (free)             A5  ○ │  PA5  → SX1262 SCK  (SPI1)
          B3  ●  │ PB3  (SWO / free)       A4  ○ │  PA4  → SX1262 NSS/CS
          B4  ●  │ PB4  (free)             A3  ○ │  PA3  → GPS TX (USART2_RX)
          B5  ●  │ PB5  (free)             A2  ○ │  PA2  → GPS RX (USART2_TX)
  [RADAR] B6  ●  │ PB6  (USART1_TX)        A1  ○ │  PA1  (free)
  [RADAR] B7  ●  │ PB7  (USART1_RX)        A0  ○ │  PA0  (KEY button)
  [I2C]   B8  ●  │ PB8  (I2C1_SCL)         C15 ○ │  PC15 (LSE)
  [I2C]   B9  ●  │ PB9  (I2C1_SDA)         C14 ○ │  PC14 (LSE)
          5V  ●  │ 5V                      C13 ○ │  PC13 (Blue LED, Active Low)
          GND ●  │ GND                    VBAT ○ │  VBAT
          3V3 ●  │ 3V3                    NRST ○ │  NRST (Reset)
                 └─────────[ SWD: A13/A14 ]────────┘
```

### Build & Flash Commands
- **Build USB CDC console (default, 96 MHz, debug over USB-C):**
  ```powershell
  .\Scripts\build_stm32f411.ps1 -DebugConsole USB_CDC
  ```
- **Build USART6 console (100 MHz, debug over PA11/PA12 USB-UART adapter):**
  ```powershell
  .\Scripts\build_stm32f411.ps1 -DebugConsole USART6
  ```
- **Flash via USB DFU (hold `BOOT0`, press `NRST`, release `BOOT0`):**
  ```powershell
  .\Scripts\flash_stm32f411.ps1 -Approve -Mode DFU
  ```
- **Flash via ST-LINK SWD:**
  ```powershell
  .\Scripts\flash_stm32f411.ps1 -Approve -Mode SWD
  ```

---

## 3. Key Architectural Differences vs. NUCLEO-F722ZE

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

---

## 3. Build & Flash

### 3.1 Build

Run from the `Dashboard` root:

```powershell
.\Scripts\build_stm32f411.ps1
```

**Toolchain:** `arm-none-eabi-gcc` (from STM32CubeCLT 1.22.0)  
**Flags:** `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -O2 -DSTM32F411xE`  
**Linker script:** `STM32F411CEUX_FLASH.ld` (512 KB Flash / 128 KB RAM)  
**Output:** `Sender_station/sensor_fusion_transmit_stm32f411/sensor_fusion_transmit/bin/sensor_fusion_transmit_f411.{elf,bin,hex,map}`

**Verified build output:** `text: 83496, data: 140, bss: 14072` (~16% flash, ~11% RAM)

### 3.2 Flash

Run from the `Dashboard` root:

```powershell
# SWD mode (requires ST-LINK probe connected)
.\Scripts\flash_stm32f411.ps1 -Approve -Mode SWD

# DFU mode (Black Pill in DFU bootloader: hold BOOT0 + press NRST, release BOOT0)
.\Scripts\flash_stm32f411.ps1 -Approve -Mode DFU
```

**DFU entry procedure:**
1. Disconnect USB power from the Black Pill.
2. Hold the **BOOT0** button (or jumper BOOT0 to 3.3V).
3. Press and release **NRST** (reset).
4. Release **BOOT0**.
5. The device enumerates as `VID=0x0483, PID=0xDF11` (STM32 DFU bootloader).
6. Flash with the DFU command above.
7. After flashing, power-cycle the board (remove BOOT0 jumper) to run the application.

**⚠️ DFU flashing notes:**
- The STM32 DFU bootloader on the WeAct Black Pill V2.0 is sensitive to block size. If `STM32CubeProgrammer` fails verification (reads back zeros), use the Python `usb1`-based DFU downloader with 256-byte blocks and `CLRSTATUS` retry between blocks.
- After flashing via DFU, USB CDC (COM11) is unavailable because `PA11`/`PA12` are now `USART6_TX`/`USART6_RX`. Use an external 3.3V USB-UART adapter on `PA11`/`PA12` for debug output, or switch debug to USB CDC (see Section 4, Option 2).

### 3.3 CubeMX Regeneration

The `.ioc` is hand-edited for F411CEU6/UFQFPN48 (CubeMX `cubemx_create_ioc` and `cubemx_plan_ioc_changes` fail for this MCU). Do not regenerate from CubeMX without re-verifying the pinout against Section 1. Use `cubemx_validate_ioc` only to check consistency, not to overwrite.

---

## 4. E2E Test Procedure (Black Pill)

Adapted from [`EndToEnd_Test_Procedure.md`](EndToEnd_Test_Procedure.md) for the F411 port.

### Prerequisites

- [ ] STM32F411 firmware built (`.\Scripts\build_stm32f411.ps1`)
- [ ] STM32F411 flashed (`.\Scripts\flash_stm32f411.ps1 -Approve -Mode DFU`)
- [ ] External 3.3V USB-UART adapter connected to `PA11` (TX) / `PA12` (RX) at 115200 baud
- [ ] Serial terminal (PuTTY, Tera Term, or `python -m serial.tools.miniterm`)
- [ ] ESP32 ground receiver built and flashed (COM3)
- [ ] React dashboard running (`npm run dev` → http://localhost:5173)

### Step 1: Verify STM32 Startup

1. Connect the USB-UART adapter to `PA11`/`PA12` (power the Black Pill via 5V/3.3V header or power-only USB cable — do not connect a host USB controller to D-/D+ while the UART adapter is attached).
2. Open serial terminal at 115200 baud on the adapter's COM port.
3. Reset the board (press NRST).
4. **Expected output:**
   ```
   Artemis TX start
   BME688 ok
   SX1262 ok
   ```
5. **If FAIL:** Check `lora_radio.h` LoRa config, BME688 I2C pull-ups, SPI wiring.

### Step 2: Verify STM32 Telemetry Transmission

1. Leave serial terminal open.
2. Wait ~15 seconds (TELEM_MS period).
3. **Expected:** Periodic telemetry packet lines appear.
4. **If no output:** Check USART2 (GPS) / USART1 (Radar) sensor drivers, LoRa TX power, antenna connection.

### Step 3: Verify ESP32 LoRa Reception

1. Connect ESP32 via USB-C (COM3).
2. Open serial monitor: `python -m serial.tools.miniterm COM3 115200`.
3. **Expected startup:**
   ```
   artemis_rx: Artemis Ground Receiver booting...
   lora_radio: SX126x radio initialized
   artemis_rx: Radio in continuous RX mode
   artemis_rx: Ground bridge initialized
   ```
4. Power on STM32 transmitter.
5. **Expected:** JSON lines appear on ESP32 serial output when LoRa packets arrive.

### Step 4: Verify Dashboard Reception

1. Open http://localhost:5173.
2. Click **Connect** in the Wireless Link card.
3. Select the ESP32 serial port (COM3).
4. **Expected:** Telemetry cards populate with live sensor data.

### Step 5: Test Report Template

```json
{
  "test_date": "2026-12-02",
  "board": "WeAct Black Pill V2.0",
  "mcu": "STM32F411CEU6",
  "firmware_version": "0.1.0-f411",
  "build_text": "83496",
  "build_data": "140",
  "build_bss": "14072",
  "flash_mode": "DFU",
  "stm32_startup": "PASS/FAIL",
  "stm32_telemetry": "PASS/FAIL",
  "esp32_lora_init": "PASS/FAIL",
  "esp32_json_output": "PASS/FAIL",
  "json_schema_match": "PASS/FAIL",
  "dashboard_connection": "PASS/FAIL",
  "dashboard_data": "PASS/FAIL",
  "overall": "PASS/FAIL",
  "notes": ""
}
```

---

## 5. Known Limitations & Workarounds

| Issue | Impact | Workaround |
|-------|--------|------------|
| **USART6 / USB FS conflict on PA11/PA12** | Cannot use USB CDC debug and USART6 debug simultaneously | Use external USB-UART adapter on PA11/PA12, or switch debug to USB CDC (reconfigure SYSCLK to 96 MHz, route `__io_putchar` through USB CDC) |
| **No ST-LINK on Black Pill** | SWD flash not available without external probe | Use DFU mode (hold BOOT0 + press NRST) |
| **DFU bootloader unreliable** | Large writes may fail verification | Use Python `usb1` DFU downloader with 256-byte blocks + `CLRSTATUS` retry |
| **`.ioc` not CubeMX-native** | `cubemx_create_ioc` / `cubemx_plan_ioc_changes` fail | Hand-edit `.ioc`; use `cubemx_validate_ioc` for consistency checks only |
| **No `UART5` / `USART3` on F411** | Radar and debug UART remapped vs F722 | Radar on `USART1` (PB6/PB7), debug on `USART6` (PA11/PA12) |
| **No `PE`/`PF` ports on UFQFPN48** | SX1262 control pins remapped | Grouped on `PB0`, `PB1`, `PB10`, `PB12`, `PB13` |

