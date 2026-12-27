#include "FLASH.h"

enum class Etapa
{
    iniciando,
    tam_invalido,
    desbloquear,
    borrar_inicial,
    leer_borrado_inicial,
    programar,
    leer_programado,
    borrar_final,
    leer_borrado_final,
    bloquear,
    ok
};

volatile Etapa etapa = Etapa::iniciando;
volatile Etapa fallo = Etapa::iniciando;
volatile FLASH::Resultado resultado = FLASH::Resultado::ok;
volatile uint32_t direccion_fallo = 0;
volatile uint32_t estado_flash = 0;
volatile bool datos_distintos = false;
volatile uint64_t valor_leido = 0;
volatile uint64_t valor_esperado = 0;
volatile FLASH::Resultado resultado_borrado_final = FLASH::Resultado::ok;
volatile FLASH::Resultado resultado_bloqueo = FLASH::Resultado::ok;

namespace
{
constexpr uint32_t pagina = 31;
constexpr uint32_t direccion = FLASH::inicio + pagina * FLASH::tam_pagina;
constexpr uint32_t tam_prueba = 128;
constexpr uint64_t borrado = UINT64_MAX;

bool comprobar(Etapa actual, uint32_t dir, uint64_t esperado)
{
    uint64_t valor = 0;
    etapa = actual;
    const FLASH::Resultado r = FLASH::leer(dir, valor);
    if (r == FLASH::Resultado::ok && valor == esperado)
        return true;
    fallo = actual;
    resultado = r;
    direccion_fallo = dir;
    estado_flash = FLASH::estado();
    if (r == FLASH::Resultado::ok) {
        datos_distintos = true;
        valor_leido = valor;
        valor_esperado = esperado;
    }
    return false;
}

bool comprobar_borrado(Etapa actual)
{
    for (uint32_t offset = 0; offset < FLASH::tam_pagina; offset += 8)
        if (!comprobar(actual, direccion + offset, borrado))
            return false;
    return true;
}

bool operacion(Etapa actual, FLASH::Resultado r)
{
    if (r == FLASH::Resultado::ok)
        return true;
    fallo = actual;
    resultado = r;
    estado_flash = FLASH::estado();
    return false;
}

uint64_t patron(uint32_t offset)
{
    return 0x0123456789abcdefULL ^ (static_cast<uint64_t>(offset) << 32 | offset);
}
}

int main()
{
    if (FLASH::tam_memoria() != 64 * 1024) {
        fallo = Etapa::tam_invalido;
        while (true) {}
    }

    etapa = Etapa::desbloquear;
    if (!operacion(Etapa::desbloquear, FLASH::desbloquear()))
        while (true) {}

    etapa = Etapa::borrar_inicial;
    bool continuar = operacion(Etapa::borrar_inicial, FLASH::borrar_pagina(pagina));
    if (continuar)
        continuar = comprobar_borrado(Etapa::leer_borrado_inicial);

    for (uint32_t offset = 0; continuar && offset < tam_prueba; offset += 8) {
        etapa = Etapa::programar;
        direccion_fallo = direccion + offset;
        continuar = operacion(Etapa::programar, FLASH::programar(direccion + offset, patron(offset)));
    }
    for (uint32_t offset = 0; continuar && offset < tam_prueba; offset += 8)
        continuar = comprobar(Etapa::leer_programado, direccion + offset, patron(offset));

    etapa = Etapa::borrar_final;
    const FLASH::Resultado borrado_final = FLASH::borrar_pagina(pagina);
    resultado_borrado_final = borrado_final;
    if (continuar)
        continuar = operacion(Etapa::borrar_final, borrado_final);
    if (continuar)
        continuar = comprobar_borrado(Etapa::leer_borrado_final);

    etapa = Etapa::bloquear;
    const FLASH::Resultado bloqueo = FLASH::bloquear();
    resultado_bloqueo = bloqueo;
    if (continuar)
        continuar = operacion(Etapa::bloquear, bloqueo);
    if (continuar) {
        direccion_fallo = 0;
        etapa = Etapa::ok;
    }
    while (true) {}
}
