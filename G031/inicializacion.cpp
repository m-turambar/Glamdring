#include "FLASH.h"
#include "PWR.h"
#include "RCC.h"

#include "inicializacion.h"

void inicializacion()
{
    FLASH::prefetch_buffer_enable();
    RCC::enable_SYSCFG_clock();
    RCC::enable_power_clock();
    PWR::configurar_regulador(PWR::Voltaje::Range_1);
}

void configurar_relojes()
{
    RCC::configurar_prescaler_APB(RCC::APB_Prescaler::P16);
    RCC::configurar_prescaler_AHB(RCC::AHB_Prescaler::P1);

    if (!RCC::is_HSI_ready())
        error();

    RCC::seleccionar_SYSCLK(RCC::SystemClockSwitch::HSISYS);
    RCC::SystemClockSwitch fuente_sysclk = RCC::status_SYSCLK();

    if (fuente_sysclk != RCC::SystemClockSwitch::HSISYS)
        error();

    RCC::configurar_prescaler_APB(RCC::APB_Prescaler::P1);
}

void error(void)
{
    while (1)
        ;
}
