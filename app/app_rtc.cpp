#include "app_rtc.h"
#include "Procesador.h"
#include "UART.h"
#include "G031/RTC_G031.h"

namespace {
UART* salida;
bool listo;

void imprimir_dos_digitos(uint8_t valor)
{
    *salida << static_cast<char>('0' + valor / 10)
            << static_cast<char>('0' + valor % 10);
}

void leer_hora()
{
    RTC::Tiempo tiempo {};
    if (!listo || !RTC::leer(tiempo)) {
        *salida << "RTC error\n";
        return;
    }
    *salida << "{t";
    imprimir_dos_digitos(tiempo.hora);
    imprimir_dos_digitos(tiempo.minuto);
    imprimir_dos_digitos(tiempo.segundo);
    *salida << "}\n";
}

void escribir_hora(uint8_t hora, uint8_t minuto, uint8_t segundo)
{
    if (!listo || !RTC::escribir({ hora, minuto, segundo })) {
        *salida << "RTC error\n";
        return;
    }
    leer_hora();
}
}

void configurar_rtc(Procesador& procesador, UART& uart)
{
    salida = &uart;
    listo = RTC::inicializar();
    procesador.rtc_get_hook = leer_hora;
    procesador.rtc_set_hook = escribir_hora;
}
