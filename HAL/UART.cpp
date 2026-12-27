//
// Created by migue on 16/06/2020.
//

#include <UART.h>
#include "RCC.h"
#include "GPIO_Port.h"
#include "NVIC.h"
#include <cstring>

UART* g_uart3 { nullptr };
UART* g_uart2 { nullptr };
UART* g_uart1 { nullptr };

/** Banderas que se usan mucho en las rutinas de comunicacion. Declararlas en el stack una y otra
 * vez no tiene mucho sentido, así que las hacemos globales */
constexpr static flag RXNE(5);
constexpr static flag TE(3);
constexpr static flag TXFNF(7); /** Reset value = 1. Exactamente el mismo bit con o sin FIFO:TXE*/
constexpr static flag TC(6);
/** No queue */
constexpr static flag TXE(7);
constexpr static flag ORE(3);
constexpr static flag ORECF(3); // ICRE Interrupt flag clear register
constexpr static flag RXNEIE(5);

/** sospechoso */
UART* UART1_ptr { nullptr };
UART* UART2_ptr { nullptr };
UART* UART3_ptr { nullptr };
UART* UART4_ptr { nullptr };

IRQn_Type get_IRQn(UART::Peripheral peripheral)
{
    switch (peripheral) {
    case UART::Peripheral::USART1:
        return USART1_IRQn;
    case UART::Peripheral::USART2:
        return USART2_IRQn;
    case UART::Peripheral::USART3:
#ifdef STM32F767xx
        return USART3_IRQn;
#else
        return USART3_4_IRQn;
#endif
    case UART::Peripheral::USART4:
#ifdef STM32F767xx
        return UART4_IRQn;
#else
        return USART3_4_IRQn;
#endif
    default:
        return HardFault_IRQn;
    }
}

static void atender_rx(UART* uart)
{
    if (uart == nullptr || uart->CR1.is_reset(RXNEIE))
        return;

    if (uart->ISR.is_set(ORE)) {
        memoria(uart->ICR) = ORECF.mask;
        uart->ore_cnt++;
    }
    if (uart->ISR.is_set(RXNE) && uart->callback != nullptr)
        uart->callback();
}

void USART1_IRQHandler(void)
{
    atender_rx(UART1_ptr);
}

void USART2_IRQHandler(void)
{
    atender_rx(UART2_ptr);
}

#ifndef STM32F767xx
void USART3_4_IRQHandler(void)
{
    atender_rx(UART3_ptr);
    atender_rx(UART4_ptr);
}
#endif

#ifdef STM32F767xx
void USART3_IRQHandler(void)
{
    atender_rx(UART3_ptr);
}

void UART4_IRQHandler(void)
{
    atender_rx(UART4_ptr);
}
#endif

UART::UART(const UART::Peripheral peripheral, size_t baud_arg, WordLength wlen)
    : peripheral(peripheral)
    , base(static_cast<size_t>(peripheral))
    , baud(baud_arg)
    , CR1(base)
    , CR2(base + 0x4)
    , CR3(base + 0x8)
    , BRR(base + 0xC)
    , GTPR(base + 0x10)
    , RTOT(base + 0x14)
    , RQR(base + 0x18)
    , ISR(base + 0x1C)
    , ICR(base + 0x20)
    , RDR(base + 0x24)
    , TDR(base + 0x28)
    , PRESC(base + 0x2C)
{
    switch (peripheral) {
    case UART::Peripheral::USART1:
        UART1_ptr = this;
        break;

    case UART::Peripheral::USART2:
        UART2_ptr = this;
        break;

    case UART::Peripheral::USART3:
        UART3_ptr = this;
        break;

    case UART::Peripheral::USART4:
        UART4_ptr = this;
        break;
    }

    enable_clock();
    cfg_word_length(wlen);
    cfg_baud(baud);
    /** stop bits by default are 1 */
    init_gpios();
}

/** Nota
 * Es preferible delegarle los detalles de la implementación al RCC porque éste último puede cambiar de micro a micro
 * y nuestro driver permanecer relativamente constante. Así hacemos una apuesta hacia mayor portabilidad. */
void UART::enable_clock() const
{
    switch (peripheral) {
    case UART::Peripheral::USART1:
        RCC::enable_USART1_clock();
        break;

    case UART::Peripheral::USART2:
        RCC::enable_USART2_clock();
        break;

    case UART::Peripheral::USART3:
        RCC::enable_USART3_clock();
        break;

    case UART::Peripheral::USART4:
        RCC::enable_USART4_clock();
        break;
    }
}

const UART& UART::enable_fifo()
{
    flag FIFOEN(29);
    CR1.set(FIFOEN);
    con_fifo = true;

    return *this;
}

void UART::enable() const
{
    flag UE(0);
    CR1.set(UE);

    /** Habilitamos la recepción de datos */
    flag RE(2);
    CR1.set(RE);
}

const UART& UART::enable_interrupt_rx(void (*callback_arg)(), uint8_t priority)
{
    if (callback_arg == nullptr)
        return *this;
    callback = callback_arg;
    CR1.set(RXNEIE);
    const IRQn_Type IRQn = get_IRQn(peripheral);
    NVIC_SetPriority(IRQn, priority);
    NVIC_EnableIRQ(IRQn);
    return *this;
}

void UART::cfg_word_length(const UART::WordLength len) const
{
    constexpr bitfield M0(1, 12);
    constexpr bitfield M1(1, 28);
    const auto value = static_cast<uint8_t>(len);
    size_t temp = memoria(CR1) & !M0 & !M1;
    temp |= M0(value & 1u) | M1((value >> 1) & 1u);
    memoria(CR1) = temp;
}

void UART::cfg_stop_bits(const UART::StopBits bits) const
{
    CR2.write(bitfield(2, 12, static_cast<size_t>(bits)));
}

void UART::cfg_baud(size_t baud) const
{
    /** Hasta que no hayamos programado el RCC: */
    if (baud == 0)
        return;
    const size_t freq = 16000000u;
    BRR.write(bitfield(16, 0, freq / baud));
}

void UART::cfg_parity(const UART::Parity parity) const
{
    constexpr flag PCE(10);
    constexpr flag PS(9);
    size_t temp = memoria(CR1) & !PCE & !PS;
    if (parity != Parity::None)
        temp |= PCE.mask;
    if (parity == Parity::Odd)
        temp |= PS.mask;
    memoria(CR1) = temp;
}

void UART::init_gpios()
{
#if defined(STM32G070xx)
    if (peripheral == Peripheral::USART2) {
        RCC::enable_port_clock(RCC::GPIO_Port::A);
        GPIO::PORTA.pin_for_UART(2, GPIO::AlternFunct::AF1);
        GPIO::PORTA.pin_for_UART(3, GPIO::AlternFunct::AF1);
    } else if (peripheral == Peripheral::USART3) {
        /** No es la única configuración posible, también es viable en puerto C 4,11 con otro AF val */
        RCC::enable_port_clock(RCC::GPIO_Port::D);
        GPIO::PORTD.pin_for_UART(8, GPIO::AlternFunct::AF0); // TX
        GPIO::PORTD.pin_for_UART(9, GPIO::AlternFunct::AF0); // RX
    }

#elif defined(STM32G031xx)
    if (peripheral == Peripheral::USART1) {
        RCC::enable_port_clock(RCC::GPIO_Port::B);
        GPIO::PORTB.pin_for_UART(6, GPIO::AlternFunct::AF0); // TX
        GPIO::PORTB.pin_for_UART(7, GPIO::AlternFunct::AF0); // RX
    }
    if (peripheral == Peripheral::USART2) {
        RCC::enable_port_clock(RCC::GPIO_Port::A);
        GPIO::PORTA.pin_for_UART(2, GPIO::AlternFunct::AF1);
        GPIO::PORTA.pin_for_UART(3, GPIO::AlternFunct::AF1);
    }

#elif defined(STM32F767xx)
    if (peripheral == Peripheral::USART2) {
        RCC::enable_port_clock(RCC::GPIO_Port::D);
        GPIO::PORTD.pin_for_UART(5, GPIO::AlternFunct::AF7); // TX
        GPIO::PORTD.pin_for_UART(6, GPIO::AlternFunct::AF7); // RX
    } else if (peripheral == Peripheral::USART3) {
        RCC::enable_port_clock(RCC::GPIO_Port::D);
        GPIO::PORTD.pin_for_UART(8, GPIO::AlternFunct::AF7); // TX
        GPIO::PORTD.pin_for_UART(9, GPIO::AlternFunct::AF7); // RX
    }
#endif
}

void UART::receiveq(uint8_t* buffer, size_t sz) const
{
    constexpr flag RXFNE(5);

    for (size_t i = 0; i < sz; ++i) {
        while (ISR.is_reset(RXFNE)) {
        }
        buffer[i] = memoria(RDR);
    }
}

bool UART::available() const
{
    return ISR.is_set(RXNE);
}

uint8_t UART::read_byte() const
{
    while (ISR.is_reset(RXNE)) {
    }
    return memoria(RDR);
}

void UART::transmitq(const uint8_t* buffer, size_t sz) const
{
    if (sz == 0)
        return;
    bitfield tdr(9, 0);
    CR1.set(TE);

    for (size_t i = 0; i < sz; ++i) {
        while (ISR.is_reset(TXFNF)) {
        } /** esperamos hasta que la queue de tranmision deje de estar llena */
        memoria(TDR) = tdr(buffer[i]);
    }
    while (ISR.is_reset(TC)) {
    } /** esperamos hasta que la transmision termine */
}

void UART::write_byte(uint8_t b) const
{
    CR1.set(TE);
    if (con_fifo) {
        while (ISR.is_reset(TXFNF)) {
        }
        memoria(TDR) = b;

    } else {
        while (ISR.is_reset(TXE)) {
        }
        memoria(TDR) = b;
    }
}

const UART& UART::operator<<(uint8_t b) const
{
    write_byte(b);
    while (ISR.is_reset(TC)) {
    } /** esperamos hasta que la transmision termine */
    return *this;
}

const UART& UART::operator<<(const char b) const
{
    write_byte(b);
    while (ISR.is_reset(TC)) {
    } /** esperamos hasta que la transmision termine */
    return *this;
}

const UART& UART::operator<<(uint16_t hw) const
{
    write_byte((hw >> 8) & 0xFF);
    write_byte(hw & 0xFF);
    while (ISR.is_reset(TC)) {
    } /** esperamos hasta que la transmision termine */
    return *this;
}

/** el chequeo de TC sólo se hace al finalizar la tramisión de todos los caracteres */
const UART& UART::operator<<(const char* buffer) const
{
    const size_t sz = std::strlen(buffer);
    if (sz == 0)
        return *this;
    CR1.set(TE);

    for (size_t i = 0; i < sz; ++i) {
        write_byte(buffer[i]);
    }
    while (ISR.is_reset(TC)) {
    } /** esperamos hasta que la transmision termine */
    return *this;
}
