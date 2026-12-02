#!/usr/bin/env pwsh
# Build script for STM32F411CEU6 (WeAct Black Pill V2.0) sensor_fusion_transmit
# Usage: .\Scripts\build_stm32f411.ps1 [-DebugConsole USB_CDC|USART6]

param(
    [ValidateSet("USB_CDC", "USART6")]
    [string]$DebugConsole = "USB_CDC"
)

$ErrorActionPreference = "Stop"

$usbCdcDefine = if ($DebugConsole -eq "USB_CDC") { "-DDEBUG_CONSOLE_USB_CDC=1" } else { "-DDEBUG_CONSOLE_USB_CDC=0" }

# Ensure STM32CubeCLT GNU tools are on PATH if not already present
if (-not (Get-Command "arm-none-eabi-gcc" -ErrorAction SilentlyContinue)) {
    $cltBin = "C:\ST\STM32CubeCLT_1.22.0\GNU-tools-for-STM32\bin"
    if (Test-Path $cltBin) {
        $env:PATH = "$cltBin;$env:PATH"
    }
}

$CC = "arm-none-eabi-gcc"
$AS = "arm-none-eabi-as"
$OBJCOPY = "arm-none-eabi-objcopy"
$SIZE = "arm-none-eabi-size"

# Project paths
$ROOT = Split-Path -Parent $PSScriptRoot
$PROJECT = "$ROOT/Sender_station/sensor_fusion_transmit_stm32f411/sensor_fusion_transmit"
$SRC_DIR = "$PROJECT/Core/Src"
$INC_DIR = "$PROJECT/Core/Inc"
$STARTUP_DIR = "$PROJECT/Core/Startup"
$DRIVERS_DIR = "$PROJECT/Drivers"
$HAL_SRC_DIR = "$DRIVERS_DIR/STM32F4xx_HAL_Driver/Src"
$SX126X_DIR = "$PROJECT/sx126x_driver/src"
$USB_MW_DIR = "$PROJECT/Middlewares/ST/STM32_USB_Device_Library"
$LD_SCRIPT = "$PROJECT/STM32F411CEUX_FLASH.ld"
$BSEC_LIB = "$PROJECT/Core/Lib/bsec/libalgobsec.a"

# Output
$BIN_DIR = "$PROJECT/bin"
$OBJ_DIR = "$BIN_DIR/obj"
$HAL_OBJ_DIR = "$OBJ_DIR/hal"
$SX126X_OBJ_DIR = "$OBJ_DIR/sx126x"
foreach ($d in @($BIN_DIR, $OBJ_DIR, $HAL_OBJ_DIR, $SX126X_OBJ_DIR)) {
    if (-not (Test-Path $d)) {
        New-Item -ItemType Directory -Path $d -Force | Out-Null
    }
}
$ELF = "$BIN_DIR/sensor_fusion_transmit_f411.elf"
$HEX = "$BIN_DIR/sensor_fusion_transmit_f411.hex"
$BIN = "$BIN_DIR/sensor_fusion_transmit_f411.bin"
$MAP = "$BIN_DIR/sensor_fusion_transmit_f411.map"

# Compiler flags for STM32F411CEU6 Cortex-M4F (single-precision FPU)
$CFLAGS = @(
    "-mcpu=cortex-m4"
    "-mfpu=fpv4-sp-d16"
    "-mfloat-abi=hard"
    "-mthumb"
    "-O2"
    "-g3"
    "-Wall"
    "-fmessage-length=0"
    "-ffunction-sections"
    "-fdata-sections"
    "-fno-common"
    "-DSTM32F411xE"
    "-DUSE_HAL_DRIVER"
    "-DDEBUG"
    $usbCdcDefine
)

# Include paths
$INCLUDES = @(
    "-I$INC_DIR"
    "-I$DRIVERS_DIR/STM32F4xx_HAL_Driver/Inc"
    "-I$DRIVERS_DIR/STM32F4xx_HAL_Driver/Inc/Legacy"
    "-I$DRIVERS_DIR/CMSIS/Include"
    "-I$DRIVERS_DIR/CMSIS/Device/ST/STM32F4xx/Include"
    "-I$SX126X_DIR"
    "-I$INC_DIR/bsec"
    "-I$INC_DIR/bsec/config"
)
if ($DebugConsole -eq "USB_CDC") {
    $INCLUDES += @(
        "-I$USB_MW_DIR/Core/Inc"
        "-I$USB_MW_DIR/Class/CDC/Inc"
    )
}

# Application & system C sources
$CSOURCES = @(
    "$SRC_DIR/main.c"
    "$SRC_DIR/stm32f4xx_hal_msp.c"
    "$SRC_DIR/stm32f4xx_it.c"
    "$SRC_DIR/system_stm32f4xx.c"
    "$SRC_DIR/bme68x.c"
    "$SRC_DIR/bme688_port.c"
    "$SRC_DIR/gps_ubx.c"
    "$SRC_DIR/ld2412.c"
    "$SRC_DIR/sx126x_hal_stm32.c"
    "$SRC_DIR/syscalls.c"
    "$SRC_DIR/sysmem.c"
    "$SRC_DIR/app.c"
    "$SRC_DIR/bsec_wrapper.c"
    "$SRC_DIR/lcd_i2c.c"
    "$SRC_DIR/proto.c"
    "$SRC_DIR/lora_radio.c"
    "$INC_DIR/bsec/config/bsec_config.c"
)
if ($DebugConsole -eq "USB_CDC") {
    $CSOURCES += @(
        "$SRC_DIR/usb_device.c"
        "$SRC_DIR/usbd_conf.c"
        "$SRC_DIR/usbd_desc.c"
        "$SRC_DIR/usbd_cdc_if.c"
        "$USB_MW_DIR/Core/Src/usbd_core.c"
        "$USB_MW_DIR/Core/Src/usbd_ctlreq.c"
        "$USB_MW_DIR/Core/Src/usbd_ioreq.c"
        "$USB_MW_DIR/Class/CDC/Src/usbd_cdc.c"
    )
}

$ASOURCES = @(
    "$STARTUP_DIR/startup_stm32f411xe.s"
)

$SX126X_SOURCES = @(
    "$SX126X_DIR/sx126x.c"
    "$SX126X_DIR/sx126x_driver_version.c"
    "$SX126X_DIR/sx126x_bpsk.c"
    "$SX126X_DIR/sx126x_lr_fhss.c"
    "$SX126X_DIR/lr_fhss_mac.c"
)

$HAL_SOURCES = @(
    "$HAL_SRC_DIR/stm32f4xx_hal.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_cortex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_dma.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_dma_ex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_exti.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_flash.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_flash_ex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_gpio.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_i2c.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_i2c_ex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_pwr.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_pwr_ex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_rcc.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_rcc_ex.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_spi.c"
    "$HAL_SRC_DIR/stm32f4xx_hal_uart.c"
)
if ($DebugConsole -eq "USB_CDC") {
    $HAL_SOURCES += @(
        "$HAL_SRC_DIR/stm32f4xx_hal_pcd.c"
        "$HAL_SRC_DIR/stm32f4xx_hal_pcd_ex.c"
        "$HAL_SRC_DIR/stm32f4xx_ll_usb.c"
    )
}

$OBJECTS = @()

# Generate compile_commands.json for clangd / IDE IntelliSense
$cdbEntries = @()
$allC = @($CSOURCES) + @($SX126X_SOURCES) + @($HAL_SOURCES)
foreach ($src in $allC) {
    $normSrc = ($src -replace "\\", "/")
    $cdbEntries += [ordered]@{
        directory = ($PROJECT -replace "\\", "/")
        arguments = @($CC) + $CFLAGS + $INCLUDES + @("-c", $normSrc)
        file      = $normSrc
    }
}
$cdbEntries | ConvertTo-Json -Depth 4 | Set-Content -Path "$PROJECT/compile_commands.json" -Encoding UTF8

Write-Host "=== STM32F411CEU6 (WeAct Black Pill V2.0) Build [DebugConsole=$DebugConsole] ===" -ForegroundColor Cyan

Write-Host "Step 1: Compiling Core C sources..." -ForegroundColor Green
foreach ($src in $CSOURCES) {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($src)
    $obj = "$OBJ_DIR/$base.o"
    $OBJECTS += $obj
    & $CC @CFLAGS @INCLUDES -c "$src" -o "$obj"
    if ($LASTEXITCODE -ne 0) { throw "Failed to compile $src" }
}

Write-Host "Step 2: Compiling sx126x_driver sources..." -ForegroundColor Green
foreach ($src in $SX126X_SOURCES) {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($src)
    $obj = "$SX126X_OBJ_DIR/$base.o"
    $OBJECTS += $obj
    if (-not (Test-Path $obj) -or (Get-Item $src).LastWriteTime -gt (Get-Item $obj).LastWriteTime) {
        & $CC @CFLAGS @INCLUDES -c "$src" -o "$obj"
        if ($LASTEXITCODE -ne 0) { throw "Failed to compile $src" }
    }
}

Write-Host "Step 3: Compiling STM32F4xx HAL sources..." -ForegroundColor Green
foreach ($src in $HAL_SOURCES) {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($src)
    $obj = "$HAL_OBJ_DIR/$base.o"
    $OBJECTS += $obj
    if (-not (Test-Path $obj) -or (Get-Item $src).LastWriteTime -gt (Get-Item $obj).LastWriteTime) {
        & $CC @CFLAGS @INCLUDES -c "$src" -o "$obj"
        if ($LASTEXITCODE -ne 0) { throw "Failed to compile $src" }
    }
}

Write-Host "Step 4: Assembling startup..." -ForegroundColor Green
foreach ($src in $ASOURCES) {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($src)
    $obj = "$OBJ_DIR/$base.o"
    $OBJECTS += $obj
    & $AS -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb "$src" -o "$obj"
    if ($LASTEXITCODE -ne 0) { throw "Failed to assemble $src" }
}

Write-Host "Step 5: Linking ELF..." -ForegroundColor Green
$LDFLAGS = @(
    "-mcpu=cortex-m4"
    "-mfpu=fpv4-sp-d16"
    "-mfloat-abi=hard"
    "-mthumb"
    "-T$LD_SCRIPT"
    "--specs=nosys.specs"
    "--specs=nano.specs"
    "-Wl,-Map=$MAP"
    "-Wl,--gc-sections"
    "-static"
)
& $CC @LDFLAGS @OBJECTS $BSEC_LIB "-Wl,--start-group" -lc -lm "-Wl,--end-group" -o "$ELF"
if ($LASTEXITCODE -ne 0) { throw "Link failed" }

Write-Host "Step 6: Generating .bin and .hex + checking size..." -ForegroundColor Green
& $OBJCOPY -O binary "$ELF" "$BIN"
& $OBJCOPY -O ihex "$ELF" "$HEX"
& $SIZE "$ELF"

Write-Host "Build succeeded: $ELF" -ForegroundColor Cyan
