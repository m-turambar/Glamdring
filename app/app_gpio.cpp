//
// Created by migue on 29/12/2021.
//

#include "app_gpio.h"
#include <cstring>

static bool extraer_nombre_pin(const char* comando, char (&nombre)[4])
{
    if (comando[0] < 'a' || comando[0] > 'z'
        || comando[1] < '0' || comando[1] > '9')
        return false;

    size_t longitud = 2;
    if (comando[longitud] >= '0' && comando[longitud] <= '9')
        ++longitud;
    if (comando[longitud] >= '0' && comando[longitud] <= '9')
        return false;
    for (size_t i = 0; i < longitud; ++i)
        nombre[i] = comando[i];
    nombre[longitud] = '\0';
    return true;
}

void listar_gpio(GPIO::pin* const* pines, size_t cantidad, UART& uart)
{
    uart << "GPIO:";
    for (size_t i = 0; i < cantidad; ++i) {
        uart << " " << pines[i]->id();
        if (pines[i]->label()[0] != '\0')
            uart << "_" << pines[i]->label();
    }
    uart << "\n";
}

GPIO::pin* buscar_pin(const char* comando, GPIO::pin* const* pines, size_t arr_sz)
{
    char nombre_buscado[4];
    if (!extraer_nombre_pin(comando, nombre_buscado))
        return nullptr;

    for (size_t i = 0; i < arr_sz; ++i) {
        if (std::strcmp(pines[i]->id(), nombre_buscado) == 0)
            return pines[i];
    }
    return nullptr;
}

bool parsear_milisegundos(const char* texto, uint16_t& milisegundos)
{
    if (*texto == '\0')
        return false;

    uint32_t valor = 0;
    for (; *texto != '\0'; ++texto) {
        if (*texto < '0' || *texto > '9')
            return false;
        valor = valor * 10 + (*texto - '0');
        if (valor > 65535)
            return false;
    }
    if (valor == 0)
        return false;
    milisegundos = static_cast<uint16_t>(valor);
    return true;
}

void encender_pin_durante(basic_timer* tim, GPIO::pin& pin, uint16_t milisegundos)
{
    pin.set_output();
    tim->configure_mode(basic_timer::Mode::OnePulseMode);
    tim->configurar_periodo_ms(milisegundos);
    tim->callback_data = &pin;
    tim->callback = [](void* arg) {
        auto p = static_cast<GPIO::pin*>(arg);
        p->reset_output();
    };
    tim->enable_interrupt(tim->callback);
    tim->start();
}

void toggle_pin_for(basic_timer* tim, GPIO::pin& pin, uint16_t milisegundos)
{
    pin.toggle();
    tim->configure_mode(basic_timer::Mode::OnePulseMode);
    tim->configurar_periodo_ms(milisegundos);
    tim->callback_data = &pin;
    tim->callback = [](void* arg) {
        auto p = static_cast<GPIO::pin*>(arg);
        p->toggle();
    };
    tim->enable_interrupt(tim->callback);
    tim->start();
}

void encender_pin_durante(general_timer* tim, GPIO::pin& pin, uint16_t milisegundos)
{
    pin.set_output();
    tim->configure(general_timer::Mode::OnePulseMode);
    tim->configurar_periodo_ms(milisegundos);
    tim->callback_data = &pin;
    tim->callback_update = [](void* arg) {
        auto p = static_cast<GPIO::pin*>(arg);
        p->reset_output();
    };
    tim->enable_interrupt(tim->callback_update, general_timer::InterruptType::UIE);
    tim->start();
}

void toggle_pin_for(general_timer* tim, GPIO::pin& pin, uint16_t milisegundos)
{
    pin.toggle();
    tim->configure(general_timer::Mode::OnePulseMode);
    tim->configurar_periodo_ms(milisegundos);
    tim->callback_data = &pin;
    tim->callback_update = [](void* arg) {
        auto p = static_cast<GPIO::pin*>(arg);
        p->toggle();
    };
    tim->enable_interrupt(tim->callback_update, general_timer::InterruptType::UIE);
    tim->start();
}
