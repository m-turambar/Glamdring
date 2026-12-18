#include "RTC_G031.h"
#include "RCC_G031.h"
#include "helpers.h"

namespace RTC {
namespace {
constexpr registro PWR_CR1 { 0x40007000 };
constexpr registro RCC_APBENR1 { 0x4002103c };
constexpr registro RCC_BDCR { 0x4002105c };
constexpr registro RCC_CSR { 0x40021060 };
constexpr registro TR { 0x40002800 };
constexpr registro DR { 0x40002804 };
constexpr registro ICSR { 0x4000280c };
constexpr registro PRER { 0x40002810 };
constexpr registro CR { 0x40002818 };
constexpr registro WPR { 0x40002824 };

constexpr flag DBP { 8 };
constexpr flag RTCAPBEN { 10 };
constexpr flag LSION { 0 };
constexpr flag LSIRDY { 1 };
constexpr flag RTCEN { 15 };
constexpr flag INIT { 7 };
constexpr flag INITF { 6 };
constexpr flag RSF { 5 };
constexpr flag INITS { 4 };
constexpr flag FMT { 6 };
constexpr flag BYPSHAD { 5 };
constexpr bitfield RTCSEL { 2, 8 };

bool esperar(registro reg, flag f)
{
    for (unsigned i = 0; i < 1000000; ++i) {
        if (reg.is_set(f))
            return true;
    }
    return false;
}

void desbloquear()
{
    memoria(WPR) = 0xca;
    memoria(WPR) = 0x53;
}

void bloquear()
{
    memoria(WPR) = 0xff;
}

bool entrar_inicializacion()
{
    ICSR.set(INIT);
    if (esperar(ICSR, INITF))
        return true;
    ICSR.reset(INIT);
    return false;
}

uint8_t bcd(uint8_t valor)
{
    return ((valor / 10) << 4) | (valor % 10);
}

uint8_t decimal(uint8_t valor)
{
    return (valor >> 4) * 10 + (valor & 0x0f);
}
}

bool inicializar()
{
    RCC::enable_power_clock();
    PWR_CR1.set(DBP);
    RCC_APBENR1.set(RTCAPBEN);

    const size_t fuente = RCC_BDCR.read_grounded(RTCSEL);
    if (fuente != 0 && fuente != 2)
        return false;
    RCC_CSR.set(LSION);
    if (!esperar(RCC_CSR, LSIRDY))
        return false;
    if (fuente == 0)
        RCC_BDCR.write(bitfield(2, 8, 2));
    RCC_BDCR.set(RTCEN);

    if (!ICSR.is_set(INITS)) {
        desbloquear();
        if (!entrar_inicializacion()) {
            bloquear();
            return false;
        }
        PRER.write(bitfield(15, 0, 249));
        PRER.write(bitfield(7, 16, 127));
        CR.reset(FMT);
        CR.reset(BYPSHAD);
        memoria(TR) = 0;
        memoria(DR) = 0x012101; // 01/01/2001, lunes
        ICSR.reset(INIT);
        bloquear();
    }
    if (CR.is_set(FMT) || CR.is_set(BYPSHAD))
        return false;
    return esperar(ICSR, RSF);
}

bool escribir(const Tiempo& tiempo)
{
    if (tiempo.hora > 23 || tiempo.minuto > 59 || tiempo.segundo > 59)
        return false;
    desbloquear();
    if (!entrar_inicializacion()) {
        bloquear();
        return false;
    }
    memoria(TR) = (static_cast<size_t>(bcd(tiempo.hora)) << 16)
        | (static_cast<size_t>(bcd(tiempo.minuto)) << 8)
        | bcd(tiempo.segundo);
    ICSR.reset(INIT);
    bloquear();
    return esperar(ICSR, RSF);
}

bool leer(Tiempo& tiempo)
{
    if (!esperar(ICSR, RSF))
        return false;
    const size_t valor = memoria(TR);
    const size_t fecha = memoria(DR);
    (void)fecha;
    desbloquear();
    ICSR.reset(RSF);
    bloquear();
    tiempo.hora = decimal((valor >> 16) & 0x3f);
    tiempo.minuto = decimal((valor >> 8) & 0x7f);
    tiempo.segundo = decimal(valor & 0x7f);
    return true;
}
}
