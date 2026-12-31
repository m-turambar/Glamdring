#pragma once
#include <cstdint>
class general_timer {
public:
    enum class Mode { OnePulseMode };
    enum class InterruptType { UIE };
    void configure(Mode) {}
    void configurar_periodo_ms(uint16_t ms) { periodo_ms = ms; }
    void enable_interrupt(void (*)(void*), InterruptType) {}
    void start() { iniciado = true; }
    uint16_t periodo_ms = 0;
    bool iniciado = false;
    void* callback_data = nullptr;
    void (*callback_update)(void*) = nullptr;
};
