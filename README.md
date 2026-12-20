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

Propuesta de actualización remota de firmware: [doc/actualizacion_firmware.txt](doc/actualizacion_firmware.txt).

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

El workflow UART echo se ejecuta en pull requests del mismo repositorio y requiere
un runner autohospedado Linux con la etiqueta `uart-echo`, Python 3 con `venv`
y acceso a `/dev/ttyUSB1`. El dispositivo conectado debe tener ya cargado un
firmware que devuelva por UART los bytes recibidos a 115200 baudios. El workflow
instala pyserial en un entorno temporal y comprueba el mensaje `This is an echo test`.
Para ejecutarlo manualmente, instala pyserial y usa `python3 test/test_echo.py`.

RTC en G031 (Control, Reles, Dongle y Dongle_4_Relays), por la UART del dispositivo:
* `{tsHHMMSS}` ajusta la hora en formato de 24 horas, por ejemplo `{ts143005}`.
* `{tg}` lee la hora. Ambas operaciones responden con `{tHHMMSS}` seguido de un salto de línea;
  ante un fallo del RTC responden `RTC error`. Los comandos inválidos se ignoran.
* Se utiliza el oscilador interno LSI nominal de 32 kHz, cuya precisión es limitada.
  El valor del reloj se conserva durante un reset mientras el dominio RTC siga alimentado,
  pero no avanza durante el reset ni funciona con alimentación VBAT. Debe ajustarse
  después de perder la alimentación. La fecha interna no se expone.

Para ejecutar las pruebas de RTC, instala `pyserial`, usa `python test/test_rtc.py`
y selecciona el número del puerto serie de la lista (incluye `/dev/ttyACM*` y
`/dev/ttyUSB*` en Linux). También se puede definir `RTC_PORT` con el nombre del
puerto para evitar la selección interactiva.

**************************************************

https://www.youtube.com/watch?v=ew0XWd-blwE&t=2509s