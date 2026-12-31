#pragma once
#include <cstdint>
class basic_timer {
public:
    enum class Mode { OnePulseMode };
    void configure_mode(Mode) {}
    void configurar_periodo_ms(uint16_t ms) { periodo_ms = ms; }
    void enable_interrupt(void (*)(void*)) {}
    void start() { iniciado = true; }
    uint16_t periodo_ms = 0;
    bool iniciado = false;
    void* callback_data = nullptr;
    void (*callback)(void*) = nullptr;
};
