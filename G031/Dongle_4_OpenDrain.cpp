#include "GPIO_Port.h"
#include "RCC.h"
#include "PWR.h"
#include "FLASH.h"
#include "UART.h"
#include "NVIC.h"
#include "NRF24.h"
#include "EXTI.h"

#include "app_nrf24.h"
#include "app_gpio.h"
#include "app_rtc.h"
#include "Procesador.h"
#include <cstring>

void inicializacion();
void configurar_relojes();
void error(void);

GPIO::pin LED(GPIO::PORTA, 0, "LED");
GPIO::pin salidas[] {
    {GPIO::PORTB, 3, "Salida1"},
    {GPIO::PORTB, 4, "Salida2"},
    {GPIO::PORTA, 2, "Salida3"},
    {GPIO::PORTA, 3, "Salida4"},
};
Procesador procesador;
GPIO::pin* const pines[] {
    &LED,
    &salidas[0],
    &salidas[1],
    &salidas[2],
    &salidas[3],
};

extern "C" {
void EXTI4_15_IRQHandler(void)
{
    if (nrf_ptr != nullptr)
        nrf_ptr->irq_handler();
    EXTI::clear_pending_interrupt(4);
    NVIC_ClearPendingIRQ(EXTI4_15_IRQn);
    if (nrf_ptr != nullptr)
        nrf_ptr->clear_all_interrupts();
}
}

Buffer uart1_buf;
void callback_uart1()
{
    if (g_uart1->available()) {
        const uint8_t b = g_uart1->read_byte();
        uart1_buf.escribir(b);
    }
}

void manage_gpios(const char* comando)
{
    if (comando[0] == 'g') {
        listar_gpio(pines, sizeof(pines) / sizeof(pines[0]), *g_uart1);
        return;
    }
    GPIO::pin* pin = buscar_pin(comando, pines, sizeof(pines) / sizeof(pines[0]));
    if (pin == nullptr) {
        *g_uart1 << "GPIO error\n";
        return;
    }

    const char* accion = comando + std::strlen(pin->id());
    if (accion[0] == 't' && accion[1] != '\0') {
        uint16_t milisegundos;
        if (parsear_milisegundos(accion + 1, milisegundos))
            toggle_pin_for(tim16_ptr, *pin, milisegundos);
        else
            *g_uart1 << "GPIO error\n";
        return;
    }
    if (accion[0] != '\0' && accion[1] == '\0') {
        if (accion[0] == 't') {
            pin->toggle();
            return;
        }
        if (accion[0] == 's') {
            pin->set_output();
            return;
        }
        if (accion[0] == 'r') {
            pin->reset_output();
            return;
        }
    }
}

int main(void)
{
    inicializacion();
    configurar_relojes();

    RCC::enable_port_clock(RCC::GPIO_Port::A);
    RCC::enable_port_clock(RCC::GPIO_Port::B);

    LED.salida();
    for (const auto& salida : salidas) {
        salida.set_output();
        salida.cfg_pull(GPIO::PullResistor::NoPull)
            .cfg_output_type(GPIO::OutputType::OpenDrain)
            .cfg_speed(GPIO::Speed::VeryLow)
            .cfg_mode(GPIO::Mode::Output);
    }
    procesador.gpio_hook = manage_gpios;
    procesador.nrf_hook = process_buffer;

    UART uart1(UART::Peripheral::USART1, 115200);
    g_uart1 = &uart1;
    uart1.enable();
    uart1.enable_fifo();
    uart1.enable_interrupt_rx(callback_uart1);
    configurar_rtc(procesador, uart1);
    uart1 << "Hola soy dongle_4_opendrain\n";

    const GPIO::pin radio_ce(GPIO::PORTB, 1);
    const GPIO::pin radio_irq(GPIO::PORTA, 4);
    const GPIO::pin radio_nss(GPIO::PORTB, 0);

    SPI spi1(SPI::Peripheral::SPI1_I2S1);
    spi1.inicializar();

    NRF24_uart_buffer = &uart1_buf;
    NRF24 radio(spi1, radio_nss, radio_ce);
    nrf_ptr = &radio;
    radio.encender(NRF24::Modo::RX);
    radio.escribir_registro(NRF24::Registro::RF_CH, 0b100000);

    radio.rx_dr_callback = callback_nrf24_rx;
    radio.tx_ds_callback = callback_nrf24_tx_ds;
    radio.max_rt_callback = callback_nrf24_max_rt;
    radio_irq.pin_for_interrupt(EXTI4_15_IRQn);

    general_timer t16(GeneralTimer::TIM16);

    while (true) {
        if (uart1_buf.available()) {
            uint8_t b = uart1_buf.leer();
            *g_uart1 << b;
            procesador.procesar_mensaje(b);
        }
    }
}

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
