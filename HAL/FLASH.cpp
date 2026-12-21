//
// Created by migue on 07/12/2020.
//

#include "FLASH.h"

namespace FLASH
{
constexpr size_t base { 0x40022000 };

constexpr registro ACR { base };
/**********************************************/
constexpr registro KEYR { base + 0x08 };
constexpr registro OPT_KEYR { base + 0x0C };
constexpr registro SR { base + 0x10 };
constexpr registro CR { base + 0x14 };
constexpr registro ECCR { base + 0x18 };
/**********************************************/

constexpr registro OPTR { base + 0x20 };
/**********************************************/
/**********************************************/
constexpr registro WRP1AR { base + 0x2C };
constexpr registro WRP1BR { base + 0x30 };

void prefetch_buffer_enable()
{
    constexpr flag PRFTEN(8);
    ACR.set(PRFTEN);
}

#if defined(STM32G031xx)
namespace
{
constexpr reg16 FLASH_SIZE { 0x1fff75e0 };
constexpr flag BSY1 { 16 };
constexpr flag CFGBSY { 18 };
constexpr flag LOCK { 31 };
constexpr flag PG { 0 };
constexpr flag PER { 1 };
constexpr flag STRT { 16 };
constexpr flag ICEN { 9 };
constexpr flag ICRST { 11 };
constexpr uint32_t errores = 0x3fa;
constexpr uint32_t eop = 1;
constexpr uint32_t modos = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 18);

bool ocupado()
{
    return SR.is_set(BSY1) || SR.is_set(CFGBSY);
}

bool direccion_valida(uint32_t direccion)
{
    const uint32_t tam = tam_memoria();
    return tam >= 8 && direccion >= inicio && direccion - inicio <= tam - 8
        && (direccion & 7u) == 0;
}

Resultado preparar()
{
    if (ocupado() || (memoria(CR) & modos) != 0)
        return Resultado::ocupado;
    if (CR.is_set(LOCK))
        return Resultado::bloqueado;
    memoria(SR) = errores | eop;
    return Resultado::ok;
}

Resultado finalizar()
{
    while (ocupado()) {}
    const Resultado resultado = (memoria(SR) & errores) ? Resultado::error : Resultado::ok;
    const bool cache_habilitado = ACR.is_set(ICEN);
    if (cache_habilitado)
        ACR.reset(ICEN);
    ACR.set(ICRST);
    ACR.reset(ICRST);
    if (cache_habilitado)
        ACR.set(ICEN);
    return resultado;
}
}

uint32_t tam_memoria()
{
    const uint32_t tam_kb = memoria16(FLASH_SIZE);
    return tam_kb <= 64 ? tam_kb * 1024u : 0;
}

Resultado desbloquear()
{
    if (ocupado())
        return Resultado::ocupado;
    if (CR.is_set(LOCK)) {
        memoria(KEYR) = 0x45670123;
        memoria(KEYR) = 0xcdef89ab;
    }
    return CR.is_set(LOCK) ? Resultado::bloqueado : Resultado::ok;
}

Resultado bloquear()
{
    if (ocupado() || (memoria(CR) & modos) != 0)
        return Resultado::ocupado;
    CR.set(LOCK);
    return Resultado::ok;
}

Resultado leer(uint32_t direccion, uint64_t& valor)
{
    if (!direccion_valida(direccion))
        return Resultado::argumento_invalido;
    if (ocupado())
        return Resultado::ocupado;
    const uint32_t bajo = memoria(registro { direccion });
    const uint32_t alto = memoria(registro { direccion + 4 });
    valor = (static_cast<uint64_t>(alto) << 32) | bajo;
    return Resultado::ok;
}

Resultado programar(uint32_t direccion, uint64_t valor)
{
    if (!direccion_valida(direccion))
        return Resultado::argumento_invalido;
    const Resultado resultado = preparar();
    if (resultado != Resultado::ok)
        return resultado;
    CR.set(PG);
    memoria(registro { direccion }) = static_cast<uint32_t>(valor);
    memoria(registro { direccion + 4 }) = static_cast<uint32_t>(valor >> 32);
    const Resultado fin = finalizar();
    CR.reset(PG);
    return fin;
}

Resultado borrar_pagina(uint32_t pagina)
{
    if (pagina >= tam_memoria() / tam_pagina)
        return Resultado::argumento_invalido;
    const Resultado resultado = preparar();
    if (resultado != Resultado::ok)
        return resultado;
    CR.write(bitfield { 10, 3, pagina });
    CR.set(PER);
    CR.set(STRT);
    const Resultado fin = finalizar();
    CR.reset(PER);
    return fin;
}

uint32_t estado()
{
    return memoria(SR);
}
#endif

} // namespace FLASH
