#pragma once

#include "helpers.h"

void null_execution(uint8_t b = 0);
void null_execution(uint16_t a = 0);
void null_execution(uint16_t a = 0, uint8_t b = 0);
void null_execution();
void null_execution(uint8_t a, uint8_t b, uint8_t c);
void null_execution(Buffer& buf);
void null_execution(const char* texto);
void default_reset_hook(uint8_t b);

struct Procesador
{
    Procesador()
    {}

    enum class Proceso {
        None,
        Accel,
        DAC,
        Freq,
        PWM,
        NRF,
        GPIO,
        RTC,
        Reset,
        Test
    };

    void procesar_mensaje(uint8_t b);
    void (*dac_hook)(uint16_t dac_data) { &null_execution };
    void (*freq_hook)(uint16_t microseconds_period) { &null_execution };
    void (*accel_hook)(uint16_t) { &null_execution };
    void (*pwm_hook)(uint16_t pwm_pulse_width, uint8_t pwm_canal) { &null_execution };
    void (*nrf_hook)(Buffer& buffer) { &null_execution };
    void (*gpio_hook)(const char* texto) { &null_execution };
    void (*rtc_get_hook)() { &null_execution };
    void (*rtc_set_hook)(uint8_t hora, uint8_t minuto, uint8_t segundo) { &null_execution };
    void (*reset_hook)(uint8_t b) { &default_reset_hook };
    void (*test_hook)(uint8_t b)  { &null_execution };

private:
    bool procesar_interno(const uint8_t b) ;
    void ejecutar_mensaje();
    void clear_status();

    bool procesando{false};
    Proceso proceso {Proceso::None};
    int brace_cnt {0};
    
    uint16_t pwm_pulse_width {0};
    uint16_t microseconds_period {0};
    uint16_t dac_data {0};
    uint8_t pwm_canal {0};
    Buffer nrf_buf;
    char gpio_datos[10] {};
    uint8_t gpio_longitud {0};
    bool gpio_invalido {false};
    uint8_t rtc_datos[7] {};
    uint8_t rtc_longitud {0};
    uint8_t reset_byte {0};
    uint8_t test_byte  {0};
};