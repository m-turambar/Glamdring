//
// Created by migue on 07/12/2020.
//

#pragma once

#include "helpers.h"

namespace FLASH
{

void prefetch_buffer_enable();

#if defined(STM32G031xx)
enum class Resultado
{
    ok,
    argumento_invalido,
    ocupado,
    bloqueado,
    error
};

constexpr uint32_t inicio = 0x08000000;
constexpr uint32_t tam_pagina = 2048;

// Operaciones síncronas sobre la memoria principal. El llamador debe reservar las
// páginas utilizadas y evitar accesos concurrentes desde interrupciones u otro código.
// Programar requiere una dirección alineada a 8 bytes y una doble palabra borrada;
// incluso escribir todos unos consume el ECC y requiere borrar antes de reprogramar.
uint32_t tam_memoria();
Resultado desbloquear();
Resultado bloquear();
Resultado leer(uint32_t direccion, uint64_t& valor);
Resultado programar(uint32_t direccion, uint64_t valor);
Resultado borrar_pagina(uint32_t pagina);
// Bits de FLASH_SR; los errores anteriores se limpian al iniciar una operación.
uint32_t estado();
#endif
};
