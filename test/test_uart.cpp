// g++ -std=c++17 -DSTM32G031xx -IHAL test/test_uart.cpp HAL/UART.cpp -o /tmp/test_uart && /tmp/test_uart
// También se puede compilar con STM32G070xx o STM32F767xx.
#include "UART.h"
#include "GPIO_Port.h"
#include "RCC.h"
#include <cassert>
#include <map>

static std::map<size_t, size_t> registers;

volatile size_t& memoria(size_t addr) { return registers[addr]; }
volatile size_t& memoria(registro reg) { return memoria(reg.addr); }
void registro::set(flag f) const { memoria(*this) |= f.mask; }
bool registro::is_set(flag f) const { return (memoria(*this) & f.mask) != 0; }
bool registro::is_reset(flag f) const { return !is_set(f); }
void registro::write(const bitfield& bf) const
{
    size_t value = memoria(*this);
    bf.overwrite(value);
    memoria(*this) = value;
}

namespace RCC {
void enable_USART1_clock() {}
void enable_USART2_clock() {}
void enable_USART3_clock() {}
void enable_USART4_clock() {}
void enable_port_clock(const GPIO_Port&) {}
}

namespace GPIO {
GPIO_Port PORTA(Port::A), PORTB(Port::B), PORTD(Port::D);
void GPIO_Port::pin_for_UART(uint8_t, AlternFunct) const {}
}

static int rx2, rx3, rx4;
static void callback2() { ++rx2; }
static void callback3() { ++rx3; }
static void callback4() { ++rx4; }

int main()
{
    constexpr size_t rxne = 1u << 5;
    constexpr size_t ore = 1u << 3;
    constexpr size_t m0 = 1u << 12;
    constexpr size_t m1 = 1u << 28;
    constexpr size_t pce = 1u << 10;
    constexpr size_t ps = 1u << 9;
    constexpr size_t unrelated = 1u << 2;

    USART1_IRQHandler();
    USART2_IRQHandler();

    UART uart2(UART::Peripheral::USART2, 9600);
    memoria(uart2.CR1) = unrelated | m0 | m1;
    uart2.cfg_word_length(UART::WordLength::Seven);
    assert(memoria(uart2.CR1) == (unrelated | m1));
    uart2.cfg_word_length(UART::WordLength::Nine);
    assert(memoria(uart2.CR1) == (unrelated | m0));
    uart2.cfg_word_length(UART::WordLength::Eight);
    assert(memoria(uart2.CR1) == unrelated);

    uart2.cfg_parity(UART::Parity::Odd);
    assert(memoria(uart2.CR1) == (unrelated | pce | ps));
    uart2.cfg_parity(UART::Parity::Even);
    assert(memoria(uart2.CR1) == (unrelated | pce));
    uart2.cfg_parity(UART::Parity::None);
    assert(memoria(uart2.CR1) == unrelated);

    memoria(uart2.CR2) = unrelated;
    memoria(uart2.CR3) = 0x1234;
    uart2.cfg_stop_bits(UART::StopBits::Two);
    assert(memoria(uart2.CR2) == (unrelated | (2u << 12)));
    uart2.cfg_stop_bits(UART::StopBits::PointFive);
    assert(memoria(uart2.CR2) == (unrelated | (1u << 12)));
    uart2.cfg_stop_bits(UART::StopBits::One);
    assert(memoria(uart2.CR2) == unrelated);
    assert(memoria(uart2.CR3) == 0x1234);

    memoria(uart2.BRR) = 0xffff;
    uart2.cfg_baud(115200);
    assert(memoria(uart2.BRR) == 16000000u / 115200u);
    uart2.cfg_baud(0);
    assert(memoria(uart2.BRR) == 16000000u / 115200u);

    uart2.enable_interrupt_rx(nullptr);
    assert((memoria(uart2.CR1) & rxne) == 0);
    memoria(uart2.ISR) = 0;
    uart2.transmitq(nullptr, 0);
    uart2 << "";
    assert((memoria(uart2.CR1) & (1u << 3)) == 0);
    memoria(uart2.ISR) = (1u << 7) | (1u << 6);
    const uint8_t bytes[] = { 0x12, 0x34 };
    uart2.transmitq(bytes, sizeof(bytes));
    assert(memoria(uart2.TDR) == 0x34);
    memoria(uart2.RDR) = 0x56;
    memoria(uart2.ISR) = rxne;
    assert(uart2.available() && uart2.read_byte() == 0x56);

    uart2.callback = callback2;
    memoria(uart2.CR1) |= rxne;
    memoria(uart2.ISR) = ore;
    USART2_IRQHandler();
    assert(rx2 == 0 && uart2.ore_cnt == 1 && memoria(uart2.ICR) == ore);
    memoria(uart2.ISR) = ore | rxne;
    USART2_IRQHandler();
    assert(rx2 == 1 && uart2.ore_cnt == 2);

    UART uart3(UART::Peripheral::USART3, 9600);
    UART uart4(UART::Peripheral::USART4, 9600);
    uart3.callback = callback3;
    uart4.callback = callback4;
    memoria(uart3.CR1) |= rxne;
    memoria(uart4.CR1) |= rxne;
    memoria(uart3.ISR) = rxne | ore;
    memoria(uart3.ICR) = 0xffff;
    memoria(uart4.ISR) = 0;
#ifdef STM32F767xx
    USART3_IRQHandler();
#else
    USART3_4_IRQHandler();
#endif
    assert(rx3 == 1 && rx4 == 0);
    assert(uart3.ore_cnt == 1 && memoria(uart3.ICR) == ore);

    memoria(uart3.ISR) = 0;
    memoria(uart4.ISR) = rxne | ore;
#ifdef STM32F767xx
    UART4_IRQHandler();
#else
    USART3_4_IRQHandler();
#endif
    assert(rx3 == 1 && rx4 == 1);
    assert(uart4.ore_cnt == 1 && memoria(uart4.ICR) == ore);

    memoria(uart4.CR1) &= ~rxne;
#ifdef STM32F767xx
    UART4_IRQHandler();
#else
    USART3_4_IRQHandler();
#endif
    assert(rx4 == 1 && uart4.ore_cnt == 1);
    uart4.callback = nullptr;
    memoria(uart4.CR1) |= rxne;
    memoria(uart4.ISR) = rxne;
#ifdef STM32F767xx
    UART4_IRQHandler();
#else
    USART3_4_IRQHandler();
#endif
    assert(rx4 == 1);
}
