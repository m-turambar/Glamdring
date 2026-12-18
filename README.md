# Glamdring
Infraestructura para microcontroladores STM32.
Desarrollo de hardware: STM32G031

El proyecto en usa una capa de abstracción del hardware (HAL) original.

Periféricos:
* MPU6050
* NRF24

Desarrollo de hardware para:
* STM32G031

El proyecto Glamdring es un éxito.

**************************************************
Dependencias:
* Compilador ARM-none-eabi. https://developer.arm.com/downloads/-/gnu-rm
* Flasher OpenOCD: https://openocd.org/pages/getting-openocd.html
* Drivers de ST. https://www.st.com/en/development-tools/stsw-link009.html

Los proyectos de firmware configurados son F767, G031 (Control, Reles, Dongle y Dongle_4_Relays)
y G070. F767 y G070 no compilaban porque faltaba
habilitar el reloj CRC en sus implementaciones de RCC.

En Dongle_4_Relays, los comandos `{g1}` a `{g4}` encienden PB3, PB4, PA2 y PA3,
respectivamente; `{g5}` a `{g8}` los apagan en el mismo orden. Las salidas
inician apagadas. Se pueden enviar comandos por UART1 o NRF24.

El workflow de pull requests compila los tres proyectos en un runner
autohospedado Linux con CMake, Make y el toolchain ARM disponibles en el PATH.
Por seguridad, no ejecuta código de pull requests provenientes de forks.

**************************************************

https://www.youtube.com/watch?v=ew0XWd-blwE&t=2509s