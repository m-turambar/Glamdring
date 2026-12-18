#pragma once

#include <cstdint>

namespace RTC {

struct Tiempo {
    uint8_t hora;
    uint8_t minuto;
    uint8_t segundo;
};

bool inicializar();
bool escribir(const Tiempo& tiempo);
bool leer(Tiempo& tiempo);

}
