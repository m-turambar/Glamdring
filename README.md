# Glamdring

Firmware y hardware para microcontroladores STM32. El firmware principal está escrito en C++17 y utiliza una capa de abstracción de hardware (HAL) propia; el código de arranque y los scripts del enlazador son específicos de cada objetivo. El código de aplicación y muchos comentarios usan identificadores y terminología en español.

## Estructura del repositorio

| Ruta | Propósito |
| --- | --- |
| `HAL/` | Drivers compartidos de periféricos y utilidades de bajo nivel: GPIO, UART, SPI, I2C, temporizadores, NRF24 y MPU6050. |
| `HAL/G031/`, `HAL/G070/`, `HAL/F767/` | Implementaciones RCC y NVIC específicas de cada MCU, seleccionadas mediante `TARGET_MCU`. |
| `app/` | Funciones compartidas de la aplicación: procesamiento de mensajes, GPIO, acelerómetro y NRF24. |
| `G031/` | Firmware para STM32G031: imágenes `Control`, `Reles` y `Dongle`. |
| `G070/`, `F767/` | Firmware para STM32G070 y STM32F767. |
| `L475/` | Experimento STM32L475 con configuración CMake propia; no está incluido en los scripts de compilación de la raíz. Verifica las rutas de inclusión y fuentes de HAL antes de considerarlo compilable. |
| `WB55/` | Documentación de placas y referencias; aquí no se define un objetivo de firmware. |
| `cmake_scripts/` | Toolchain ARM compartido, bibliotecas de objetos comunes y pasos posteriores a la compilación. |
| `gui/` | Monitor serial Tkinter con controles para interactuar con el firmware. |
| `test/` | Pruebas independientes de firmware/periféricos y scripts Python para serial y CRC. |
| `kicad/` | Diseño de la PCB transmisora, archivos de fabricación, datos de ensamble y respaldos. |
| `doc/` y carpetas `doc/`/`docs/` de los MCU | Hojas de datos, manuales de referencia, esquemáticos y notas del proyecto. |

## Arquitectura del firmware

Cada objetivo G031/G070/F767 tiene un proyecto CMake que selecciona la CPU, la definición del MCU, la ABI de punto flotante y el script del enlazador. La toolchain compartida configura `arm-none-eabi-gcc`/`g++`; los pasos comunes crean las bibliotecas de objetos `HAL` y `App`. Cada ejecutable enlaza esos objetos con su punto de entrada C++ y el código de arranque en ensamblador. Los comandos posteriores a la compilación generan archivos `.hex` y `.bin` junto al `.elf`.

La HAL compartida abstrae el acceso a periféricos mapeados en memoria y proporciona drivers para las aplicaciones. `HAL/CMakeLists.txt` selecciona los archivos RCC/NVIC específicos del MCU. La capa de aplicación incluye `Procesador`, que dirige los bytes recibidos a callbacks configurables, y módulos separados para GPIO, el acelerómetro MPU6050 y la radio NRF24.

## Compilación en Windows

Requisitos: CMake 3.21 o posterior, MinGW Makefiles (`mingw32-make`) y la toolchain ARM GNU (`arm-none-eabi-gcc`, `g++` y `objcopy`). El script `update_path.bat` agrega a `PATH` una ruta fija para la toolchain; edítalo si está instalada en otra ubicación.

Desde la raíz del repositorio, configura y compila los tres objetivos:

```bat
update_path.bat
config_all.bat
build_all.bat
```

`config_all.bat` configura `build\F767`, `build\G031` y `build\G070`. `build_all.bat` compila los tres directorios. Para compilar solo un objetivo ya configurado, por ejemplo G031:

```bat
mingw32-make --silent --directory=build/G031
```

Los artefactos se guardan en el directorio correspondiente `build/<TARGET>/`. Los scripts de la raíz no configuran ni compilan L475.

## Programación y herramientas interactivas

Los perfiles de lanzamiento de VS Code en `.vscode/launch.json` cubren G031 Control/Reles/Dongle y G070/F767. Usan Cortex-Debug con OpenOCD; actualiza las rutas locales de OpenOCD en ese archivo si es necesario. `F767/flash.bat` es un script adicional para programar ese objetivo.

La interfaz serial está en `gui/main.py` y usa Tkinter, PySerial y Matplotlib. La carpeta `test/` contiene fuentes y scripts independientes; no están conectados a los objetivos CMake del firmware ni a un comando automatizado de pruebas en la raíz.

## Referencias de hardware

La HAL propia incluye soporte para MPU6050 (I2C) y NRF24L01+ (SPI). El proyecto `kicad/` describe la placa transmisora. Los directorios de cada MCU contienen esquemáticos, hojas de datos y manuales de referencia cuando están disponibles.
