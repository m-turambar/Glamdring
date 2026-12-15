# AGENTS.md

Guidance for AI coding agents working in this repository. See also `CLAUDE.md`.

## Overview

Glamdring is a bare-metal firmware + hardware project for STM32 microcontrollers. It uses its own Hardware Abstraction Layer (HAL) instead of ST's HAL drivers (except `L475/`). Language: C++17 (C and assembly only for startup/linker files). Comments and identifiers are mostly in Spanish — keep that style.

Primary hardware target: STM32G031. External peripherals: MPU6050 (IMU, I2C) and NRF24L01+ (2.4 GHz radio, SPI).

## Repository layout

| Path | Purpose |
|------|---------|
| `HAL/` | Shared custom HAL: ADC, CRC, DAC, DMA, EXTI, FLASH, GPIO, I2C, IWDG, NVIC, PWR, SPI, UART, timers (`basic_timer`, `general_timer`), plus drivers `MPU6050`, `NRF24`, `Powerstep`. `helpers.*` has `Buffer` and register wrappers. |
| `HAL/G031`, `HAL/G070`, `HAL/F767` | MCU-specific RCC/NVIC headers, selected via the `TARGET_MCU` define. |
| `HAL/CMSIS` | CMSIS headers. |
| `app/` | Shared application logic: `Procesador` (serial command/protocol state machine), `app_acelerometro`, `app_nrf24`, `app_gpio`. |
| `G031/` | STM32G031 targets: `Control.cpp`, `Reles.cpp`, `Dongle.cpp`. |
| `G070/`, `F767/` | `G070.cpp`, `F767.cpp` targets (each with linker script and startup file). |
| `L475/` | STM32L475 IoT discovery board project (uses ST HAL; separate from custom HAL). |
| `WB55/` | Reference docs/schematics for STM32WB55 only. |
| `cmake_scripts/` | `toolchain.cmake`, `common_build_steps.cmake`, `utils.cmake` (`build_target(TARGET_NAME)`). |
| `gui/main.py` | Tkinter serial monitor with PWM control panel. |
| `test/` | C++ peripheral test programs (`pruebas_*.cpp`) and Python echo/CRC scripts. |
| `doc/`, `kicad/` | Datasheets, notes, and KiCad PCB design (`transmisor`). |

## Build

Prerequisites: `arm-none-eabi-gcc/g++`, MinGW `mingw32-make`, CMake 3.21+, OpenOCD + ST drivers (Windows-oriented `.bat` scripts).

```bat
update_path.bat    :: add ARM toolchain to PATH
config_all.bat     :: create build/ dirs, run CMake for F767, G031, G070
build_all.bat      :: build active targets (currently only G031)
mingw32-make --silent --directory=build/G031   :: build one target
clean_all.bat
```

Artifacts (`.elf`, `.hex`, `.bin`) go to `build/<TARGET>/`. Each MCU dir's `CMakeLists.txt` sets `MCPU_TARGET`, `FPU_FLAGS`, `TARGET_MCU` and the linker script, then includes the shared cmake scripts. `build_target` links `HAL` and `App` object libraries with `<TARGET_NAME>.cpp` and runs `objcopy` for `.hex`/`.bin`.

Flashing/debugging: OpenOCD via VSCode Cortex-Debug (`.vscode/launch.json`; profiles for Control, Reles, Dongle, G070, F767). There is no automated test suite; `test/` programs are flashed manually.

## Architecture conventions

- **Registers:** use `registro` / `reg16` wrappers for MMIO and `bitfield` / `flag` for bit access — never raw pointer casts in drivers.
- **`Buffer`:** circular buffer for UART RX/TX.
- **ISRs:** `extern "C"` functions defined in target `.cpp` files; peripherals exposed as global pointers (e.g. `g_uart1`, `tim2_ptr`) so ISRs can reach them.
- **Callbacks:** function pointers (e.g. NRF24 `rx_dr_callback`, `tx_ds_callback`; `Procesador` hooks like `dac_hook`, `freq_hook`) set by the application layer; defaults are `null_execution`.
- **Protocol:** `Procesador::procesar_mensaje(uint8_t)` parses serial bytes into processes (`Accel`, `DAC`, `Freq`, `PWM`, `NRF`, `GPIO`, `Reset`, `Test`).
- **MCU selection:** guard MCU-specific code with `TARGET_MCU`; keep shared code in `HAL/` and `app/` MCU-agnostic.

## Tooling notes

- `gui/main.py` and `test/*.py` need Python with `pyserial`/Tkinter for interactive serial testing.
- Keep changes surgical; don't modify vendor files (`HAL/CMSIS`, startup `.s`, linker `.ld`) unless required.
