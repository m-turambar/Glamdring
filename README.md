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

Los proyectos de firmware configurados son F767, G031 (Control, Reles, Dongle,
Dongle_4_Relays y Dongle_4_OpenDrain)
y G070. F767 y G070 no compilaban porque faltaba
habilitar el reloj CRC en sus implementaciones de RCC.

En Dongle_4_Relays se usa el ID del pin seguido de `s` (poner a 1), `r`
(poner a 0) o `t` (alternar), por ejemplo `{gb3s}` para poner Rele1 a 1.
Se puede agregar una duración a `t`, por ejemplo `{gb3t1000}` alterna el pin
por 1000 ms y lo vuelve a alternar al terminar (2 a 65535 ms).
No uses 1 ms: se acepta el comando, pero el temporizador no termina y el pin
no vuelve a su estado anterior.
Las salidas PB3, PB4, PA2 y PA3 inician apagadas. Se pueden enviar comandos
por UART1 o NRF24.

Dongle_4_OpenDrain usa los mismos pines como salidas open-drain sin
resistencias internas y los mismos comandos por ID: `s` libera la salida
(alta impedancia), `r` la conecta a tierra y `t` alterna entre ambos estados.
Inician liberadas. `t` sin duración mantiene el nuevo estado; con duración lo
alterna de nuevo al terminar.
Antes de conectarlas, verifica la compatibilidad de tensión, corriente,
referencia de tierra y estados sin alimentación con el circuito externo.

Cada uno de estos dos targets utiliza un solo temporizador para los comandos
temporizados. No envíes otro comando temporizado ni cambies el mismo pin hasta
que termine el anterior. El LED también puede cambiar por actividad de NRF24.

Comandos GPIO en los targets G031, por UART o NRF24:

* `{gg}` lista por UART los pines controlables por nombre, por ejemplo
  `GPIO: a12_LED a1_ReleA a0_ReleB` para Reles. Se listan los pines
  cuando el comando GPIO comienza por `g`, aunque tenga caracteres adicionales
  dentro del límite de nueve caracteres después del primer `g`.
* En Control y Dongle, `{g0}` y `{g1}` ponen el LED a 0 y a 1.
  En Reles, `{g0}` y `{g1}` controlan ReleA, y `{g2}` y `{g3}` ReleB.
* En open-drain, poner a 1 libera la salida y poner a 0 la conecta a tierra.
* Se conserva `{gt}` para el pulso del
  LED en Dongle o del relé A en Reles. Control sigue enviando `{gt}` por radio.

El LED también indica actividad NRF24; en Control, además, el temporizador del
botón lo actualiza periódicamente. Por ello su estado puede cambiar después de
un comando GPIO. Las respuestas a comandos recibidos por radio salen por la
UART del receptor, no se envían automáticamente de regreso por radio.

En `gui/main.py`, **Toggle remote** envía `{n/{ga0t}}`. **Ping** envía el
contenido actual del campo diez veces, inmediatamente y luego cada segundo;
respeta la opción **NRF broadcast** y se cancela al desconectar.

`GPIO::pin` guarda por separado su identificador (`id()`, por ejemplo `a0`) y
una etiqueta opcional (`label()`), sin asignar memoria dinámica. Al listar los
pines se combinan, por ejemplo como `a0_LED`. Las etiquetas de más de 27
caracteres se truncan.

La prueba de protocolo GPIO se puede ejecutar con un compilador C++17:

```sh
g++ -std=c++17 -Itest/gpio_stubs -Iapp -IHAL test/test_gpio.cpp app/Procesador.cpp app/app_gpio.cpp -o test_gpio
./test_gpio
g++ -std=c++17 -DSTM32G031xx -IHAL test/test_gpio_metadata.cpp HAL/GPIO_Port.cpp HAL/helpers.cpp HAL/EXTI.cpp -o test_gpio_metadata
./test_gpio_metadata
```

El workflow de pull requests compila los tres proyectos en un runner
autohospedado Linux con CMake, Make y el toolchain ARM disponibles en el PATH.
Por seguridad, no ejecuta código de pull requests provenientes de forks.

El workflow de master usa un único runner Linux con la etiqueta
`firmware-builder` y actualiza `~/proyectos/Glamdring` con `git pull --ff-only`
antes de ejecutar `./build_all.sh`. También se puede iniciar manualmente. El
checkout debe estar en `master`, sin cambios locales, y tener acceso a `origin`;
ejecuta `./config_all.sh` allí antes del primer build. Los binarios quedan en
`build/<TARGET>/`. Si falla la actualización o compilación, el workflow falla y
los binarios existentes pueden no corresponder al último commit.

Tras un build exitoso, el resumen del job muestra el reporte de memoria de
Dongle. También queda en `build/G031/Dongle-size.md` en el runner; no se sube
como artifact. Para generarlo localmente después de compilar Dongle:

```sh
python3 scripts/dongle_size_report.py --map build/G031/Dongle.map --elf build/G031/Dongle.elf --output build/G031/Dongle-size.md
```

Requiere Python 3.8 o posterior y `arm-none-eabi-objdump` en el PATH (también se
puede indicar con `--objdump`). El reporte muestra el mapa de secciones FLASH,
incluida una barra de direcciones muestreada (secciones pequeñas pueden no aparecer),
contribuciones de objetos y capacidad disponible. La RAM usada incluye la reserva
de heap y stack del linker, no su uso real. Las cadenas fusionadas por el linker
se agrupan cuando sus bytes no pueden atribuirse de forma fiable a un solo objeto.
El gráfico Mermaid depende del
visor Markdown; el resumen de Actions podría mostrar el código en vez del gráfico.
Las cifras reflejan el ELF y map existentes: recompila antes de generar el reporte.

El workflow UART echo se ejecuta en pull requests del mismo repositorio y requiere
un runner autohospedado Linux con la etiqueta `uart-echo`, Python 3 con `venv`
y acceso a `/dev/ttyUSB0`. El dispositivo conectado debe tener ya cargado un
firmware que devuelva por UART los bytes recibidos a 115200 baudios. El workflow
instala pyserial en un entorno temporal y comprueba el mensaje `This is an echo test`.
Para ejecutarlo manualmente, instala pyserial y usa `python3 test/test_echo.py`.
Por defecto usa `/dev/ttyUSB0`; define `UART_ECHO_PORT` para elegir otro puerto.

RTC en G031 (Control, Reles, Dongle, Dongle_4_Relays y Dongle_4_OpenDrain), por la UART del dispositivo:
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

## Prueba de FLASH en STM32G031x8

La prueba es destructiva: borra la página 31 completa (2 KiB, direcciones
`0x0800F800` a `0x0800FFFF`) y sustituye el firmware al cargarla. Úsala sólo en
un STM32G031x8 de 64 KiB dedicado a pruebas, después de respaldar sus datos y
confirmar que esa página no contiene configuración, bootloader ni datos necesarios.
El target es opcional; su linker reserva esa página y falla si la imagen invade
el espacio reservado.

```sh
cmake -S G031 -B build/G031 -G "Unix Makefiles"
cmake --build build/G031 --target pruebas_FLASH.elf
```

Carga `build/G031/pruebas_FLASH.elf` con el depurador y ejecuta hasta el bucle
final. Inspecciona `etapa`: `Etapa::ok` indica éxito; de lo contrario `fallo`,
`resultado`, `direccion_fallo` y `estado_flash` identifican el fallo. La prueba
borra y verifica toda la página, programa y verifica 128 bytes alineados, y
vuelve a borrar y verificar la página. El borrado mínimo es una página de 2 KiB,
no 128 bytes. Al fallar intenta borrar de nuevo y bloquear FLASH; un fallo de
limpieza puede dejar datos en la página, así que no se debe asumir que quedó vacía.
`resultado` refleja el resultado de la API; si la lectura tiene éxito pero los
datos no coinciden, `datos_distintos` es verdadero y `valor_leido` y
`valor_esperado` muestran la diferencia.
`resultado_borrado_final` y `resultado_bloqueo` conservan los resultados de
limpieza incluso si hubo un fallo anterior, siempre que se haya llegado a ellas.

La revisión del driver contra RM0444 confirma los campos de página y estado y
la secuencia de programación de doble palabra. Riesgos a considerar: espera
sin timeout a que termine el borrado/programación, y una lectura con error ECC
doble genera una NMI en vez de devolver `Resultado::error`. El llamador debe
reservar las páginas, evitar operaciones concurrentes y contemplar estos fallos;
la prueba requiere hardware para verificar el comportamiento real.

## Auditoría de tamaño de G031

Medición con ARM GNU 13.2.1, newlib-nano 4.4.0, CMake sin `CMAKE_BUILD_TYPE`
(sin optimización explícita), `-ffunction-sections`, `-fdata-sections` y
`--gc-sections`. Los resultados dependen del compilador, configuración y fuentes.
FLASH incluye el contenido inicial de `.data`; RAM incluye `.data`, `.bss` y
la reserva del linker de 512 bytes de heap y 1024 bytes de stack.

| Target | FLASH (bytes / 65536) | RAM (bytes / 8192) |
|---|---:|---:|
| Dongle | 29516 | 3144 |
| Reles | 29456 | 2896 |
| Dongle_4_Relays | 27208 | 2912 |

Contribución a FLASH en bytes por objeto enlazado, sumando sus secciones
retenidas de código, constantes, vectores, inicialización, datos y tablas ARM
de excepciones. El código inline se atribuye al objeto que lo contiene, no
necesariamente al archivo que lo declara. La fila restante incluye bibliotecas,
objetos de arranque del compilador, relleno y otras contribuciones del linker;
no representa una biblioteca individual.

| Archivo | Dongle | Reles | Dongle_4_Relays |
|---|---:|---:|---:|
| HAL/GPIO_Port.cpp | 2528 | 2528 | 2528 |
| HAL/UART.cpp | 2522 | 2456 | 2522 |
| HAL/NRF24.cpp | 2318 | 2318 | 2318 |
| HAL/general_timer.cpp | 2268 | 2268 | 480 |
| app/Procesador.cpp | 1971 | 1971 | 1971 |
| G031/target.cpp (Dongle, Reles o Dongle_4_Relays) | 1926 | 1932 | 1960 |
| app/app_nrf24.cpp | 1568 | 1568 | 1568 |
| HAL/G031/RTC_G031.cpp | 1274 | 1274 | 1274 |
| HAL/G031/RCC_G031.cpp | 1192 | 1192 | 892 |
| HAL/SPI.cpp | 876 | 876 | 876 |
| HAL/helpers.cpp | 766 | 766 | 766 |
| app/app_rtc.cpp | 567 | 567 | 567 |
| G031/startup_stm32g031xx.s | 266 | 266 | 266 |
| app/app_gpio.cpp | 254 | 254 | 0 |
| HAL/EXTI.cpp | 188 | 188 | 188 |
| HAL/CRC.cpp | 154 | 154 | 154 |
| HAL/PWR.cpp | 148 | 148 | 148 |
| HAL/SCB.cpp | 80 | 80 | 80 |
| HAL/FLASH.cpp | 60 | 60 | 60 |
| HAL/DMA.cpp, I2C.cpp, IWDG.cpp, MPU6050.cpp, NVIC.cpp, Powerstep.cpp y app/app_acelerometro.cpp | 0 | 0 | 0 |
| Bibliotecas, runtime y linker | 8590 | 8590 | 8590 |
| **Total FLASH** | **29516** | **29456** | **27208** |

Para reproducir el análisis desde la raíz, con el toolchain ARM en el PATH:

```sh
cmake -S G031 -B build/G031 -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=
cmake --build build/G031 --parallel --target Dongle.elf Reles.elf Dongle_4_Relays.elf
arm-none-eabi-size build/G031/Dongle.elf build/G031/Reles.elf build/G031/Dongle_4_Relays.elf
arm-none-eabi-size -A build/G031/Dongle.elf
```

Cada enlace genera su propio `build/G031/<target>.map`. En «Linker script and
memory map» se identifican las secciones retenidas y el objeto de origen;
no sumar «Discarded input sections», secciones de depuración ni `.bss` a FLASH.
`arm-none-eabi-size` incluye la reserva de heap/stack en `bss` y las tablas de
inicialización en `data`, por lo que sus columnas no equivalen directamente a
las secciones homónimas del map. Para comparar otras configuraciones, usar un
directorio de build separado:

```sh
cmake -S G031 -B build/G031-size -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build/G031-size --parallel --target Dongle.elf Reles.elf Dongle_4_Relays.elf
```

Con el mismo toolchain, `MinSizeRel` (`-Os -DNDEBUG`) produjo 18700, 18660 y
17824 bytes de FLASH respectivamente, sin cambiar la reserva de RAM. Es la
primera opción a evaluar, pero requiere pruebas en hardware de UART, radio, RTC
y salidas antes de adoptarla. El map también muestra `sprintf` desde
`app_nrf24.cpp` y código de bibliotecas y desenrollado de excepciones: investigar
su reducción manteniendo el protocolo y el comportamiento de errores, midiendo
cada cambio. No se recomienda eliminar drivers usados ni asumir que los objetos
descartados aportan ahorro adicional.

**************************************************

https://www.youtube.com/watch?v=ew0XWd-blwE&t=2509s