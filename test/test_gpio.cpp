#include "Procesador.h"
#include "app_gpio.h"
#include <cassert>
#include <string>

UART uart;
UART* g_uart1 = &uart;
std::string ultimo_comando;
unsigned llamadas_gpio = 0;
GPIO::pin led(GPIO::Port::A, 0, "LED"), pb3(GPIO::Port::B, 3, "ReleA"), pa12(GPIO::Port::A, 12);
GPIO::pin* const pines[] {
    &led,
    &pb3,
    &pa12,
};

void gpio_hook(const char* comando)
{
    ++llamadas_gpio;
    ultimo_comando = comando;
    if (comando[0] == 'g') {
        listar_gpio(pines, 3, uart);
    } else if (comando[0] == '0') {
        led.reset_output();
    } else if (comando[0] == '1') {
        led.set_output();
    }
}

void enviar(Procesador& procesador, const char* mensaje)
{
    while (*mensaje)
        procesador.procesar_mensaje(*mensaje++);
}

int main()
{
    Procesador procesador;
    procesador.gpio_hook = gpio_hook;
    enviar(procesador, "{gg}");
    assert(uart.output == "GPIO: a0_LED b3_ReleA a12\n");
    uart.output.clear();
    enviar(procesador, "{ggx}");
    assert(uart.output == "GPIO: a0_LED b3_ReleA a12\n");
    uart.output.clear();

    enviar(procesador, "{g1}{g0}");
    assert(led.sets == 1 && led.resets == 1);
    enviar(procesador, "{gb3s}");
    assert(ultimo_comando == "b3s");
    assert(pb3.sets == 0 && led.sets == 1);
    enviar(procesador, "{gb3sX}");
    assert(ultimo_comando == "b3sX");
    const unsigned llamadas_antes = llamadas_gpio;
    enviar(procesador, "{ga0t1000}");
    assert(llamadas_gpio == llamadas_antes + 1 && ultimo_comando == "a0t1000");
    enviar(procesador, "{ga15t65535}");
    assert(llamadas_gpio == llamadas_antes + 2 && ultimo_comando == "a15t65535");
    enviar(procesador, "{ga15t655350}");
    assert(llamadas_gpio == llamadas_antes + 2 && ultimo_comando == "a15t65535");

    const uint8_t con_nul[] = {'{', 'g', 'l', 's', 0, '}'};
    for (uint8_t b : con_nul)
        procesador.procesar_mensaje(b);
    assert(llamadas_gpio == llamadas_antes + 2 && ultimo_comando == "a15t65535");
    enviar(procesador, "{g}");
    assert(llamadas_gpio == llamadas_antes + 2 && ultimo_comando == "a15t65535");
    enviar(procesador, "{g1}");
    assert(ultimo_comando == "1" && led.sets == 2);

    GPIO::pin truncado(GPIO::Port::A, 3, "1234567890123456789012345678");
    GPIO::pin* const truncados[] {&truncado};
    listar_gpio(truncados, 1, uart);
    assert(uart.output == "GPIO: a3_123456789012345678901234567\n");
    uart.output.clear();

    GPIO::pin pa1(GPIO::Port::A, 1, "Rele");
    GPIO::pin* const candidatos[] {&pa1, &pa12, &led, &pb3};
    assert(buscar_pin("a0s", candidatos, 4) == &led);
    assert(buscar_pin("b3r", candidatos, 4) == &pb3);
    assert(buscar_pin("a12s", candidatos, 4) == &pa12);
    assert(buscar_pin("a1r", candidatos, 4) == &pa1);
    assert(buscar_pin("a13s", candidatos, 4) == nullptr);
    assert(buscar_pin("a123s", candidatos, 4) == nullptr);
    assert(buscar_pin("a", candidatos, 4) == nullptr);
    assert(buscar_pin("", candidatos, 4) == nullptr);

    uint16_t ms = 0;
    assert(parsear_milisegundos("1", ms) && ms == 1);
    assert(parsear_milisegundos("1000", ms) && ms == 1000);
    assert(parsear_milisegundos("65535", ms) && ms == 65535);
    assert(!parsear_milisegundos("", ms));
    assert(!parsear_milisegundos("0", ms));
    assert(!parsear_milisegundos("65536", ms));
    assert(!parsear_milisegundos("999999999999", ms));
    assert(!parsear_milisegundos("12x", ms));
    assert(!parsear_milisegundos("-1", ms));

    GPIO::pin salida(GPIO::Port::B, 4);
    general_timer timer_general;
    toggle_pin_for(&timer_general, salida, 1000);
    assert(salida.estado && timer_general.periodo_ms == 1000 && timer_general.iniciado);
    timer_general.callback_update(timer_general.callback_data);
    assert(!salida.estado && salida.toggles == 2);

    salida.set_output();
    basic_timer timer_basico;
    toggle_pin_for(&timer_basico, salida, 1);
    assert(!salida.estado && timer_basico.periodo_ms == 1 && timer_basico.iniciado);
    timer_basico.callback(timer_basico.callback_data);
    assert(salida.estado && salida.toggles == 4);
}
