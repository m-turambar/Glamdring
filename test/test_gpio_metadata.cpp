#include "../HAL/GPIO_Port.h"
#include <cassert>
#include <cstring>

int main()
{
    constexpr GPIO::GPIO_Port port_a(GPIO::Port::A);
    constexpr GPIO::GPIO_Port port_b(GPIO::Port::B);
    char label[] = "LED";
    const GPIO::pin pa12(port_a, 12, label);
    const GPIO::pin pb3(port_b, 3, "ReleA");
    const GPIO::pin sin_etiqueta(port_a, 0);
    const GPIO::pin vacia(port_a, 0, "");
    const GPIO::pin etiqueta_maxima(port_a, 15, "123456789012345678901234567");
    const GPIO::pin etiqueta_larga(port_a, 15, "1234567890123456789012345678");
    const GPIO::GPIO_Port puerto_invalido(static_cast<GPIO::Port>(0));
    const GPIO::pin pin_invalido(puerto_invalido, 0);

    assert(pa12.puerto() == GPIO::Port::A && pa12.numero() == 12);
    assert(pb3.puerto() == GPIO::Port::B && pb3.numero() == 3);
    label[0] = 'X';
    assert(std::strcmp(pa12.id(), "a12") == 0 && std::strcmp(pa12.label(), "LED") == 0);
    assert(std::strcmp(pb3.id(), "b3") == 0 && std::strcmp(pb3.label(), "ReleA") == 0);
    assert(std::strcmp(sin_etiqueta.id(), "a0") == 0 && sin_etiqueta.label()[0] == '\0');
    assert(std::strcmp(vacia.id(), "a0") == 0 && vacia.label()[0] == '\0');
    assert(std::strcmp(etiqueta_maxima.id(), "a15") == 0);
    assert(std::strcmp(etiqueta_maxima.label(), "123456789012345678901234567") == 0);
    assert(std::strcmp(etiqueta_larga.label(), "123456789012345678901234567") == 0);
    assert(pin_invalido.id()[0] == '\0');
}
