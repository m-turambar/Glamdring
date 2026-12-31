//
// Created by migue on 29/12/2021.
//
#pragma once
#include "GPIO_Port.h"
#include "general_timer.h"
#include "basic_timer.h"
#include "UART.h"

void listar_gpio(GPIO::pin* const* pines, size_t cantidad, UART& uart);
GPIO::pin* buscar_pin(const char* comando, GPIO::pin* const* pines, size_t arr_sz);
bool parsear_milisegundos(const char* texto, uint16_t& milisegundos);
void encender_pin_durante(basic_timer* tim, GPIO::pin& pin, uint16_t milisegundos);
void toggle_pin_for(basic_timer* tim, GPIO::pin& pin, uint16_t milisegundos);
void encender_pin_durante(general_timer* tim, GPIO::pin& pin, uint16_t milisegundos);
void toggle_pin_for(general_timer* tim, GPIO::pin& pin, uint16_t milisegundos);

