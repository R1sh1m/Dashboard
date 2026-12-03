# STM32F411CEU6 (WeAct Black Pill V2.0) Flash Script
# Usage: .\Scripts\flash_stm32f411.ps1 -Approve [-Mode SWD|DFU]

param(
    [switch]$Approve,
    [ValidateSet("SWD", "DFU")]
    [string]$Mode = "SWD"
)

$ErrorActionPreference = "Stop"

$rootDir = Split-Path -Parent $PSScriptRoot
$elfFile = Join-Path $rootDir "Sender_station\sensor_fusion_transmit_stm32f411\sensor_fusion_transmit\bin\sensor_fusion_transmit_f411.elf"

Write-Host "=== STM32F411CEU6 Flash Script ($Mode) ===" -ForegroundColor Cyan

if (!$Approve) {
    Write-Host "WARNING: Flashing will erase and overwrite device memory." -ForegroundColor Yellow
    Write-Host "Re-run with -Approve: .\Scripts\flash_stm32f411.ps1 -Approve [-Mode SWD|DFU]" -ForegroundColor Yellow
    exit 0
}

if (!(Test-Path $elfFile)) {
    Write-Host "ERROR: ELF file not found: $elfFile" -ForegroundColor Red
    Write-Host "Run build first: .\Scripts\build_stm32f411.ps1" -ForegroundColor Yellow
    exit 1
}

$programmer = Get-Command "STM32_Programmer_CLI" -ErrorAction SilentlyContinue
if (-not $programmer) {
    $fallback = "C:\ST\STM32CubeCLT_1.22.0\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe"
    if (Test-Path $fallback) { $programmer = $fallback }
}
if (-not $programmer) {
    Write-Host "ERROR: STM32_Programmer_CLI not found." -ForegroundColor Red
    exit 1
}

if ($Mode -eq "DFU") {
    Write-Host "Flashing via USB DFU (ensure Black Pill is in DFU mode: hold BOOT0 + press NRST)..." -ForegroundColor Cyan
    & $programmer -c port=USB1 -w $elfFile -v -s
} else {
    Write-Host "Flashing via ST-LINK SWD (under reset)..." -ForegroundColor Cyan
    & $programmer -c port=SWD mode=UR freq=1000 -w $elfFile -v -rst
}

if ($LASTEXITCODE -eq 0) {
    Write-Host "Flash succeeded." -ForegroundColor Green
} else {
    Write-Host "Flash failed (exit code $LASTEXITCODE)." -ForegroundColor Red
    exit $LASTEXITCODE
}
