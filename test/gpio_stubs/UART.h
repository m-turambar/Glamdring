#pragma once
#include <string>

class UART {
public:
    const UART& operator<<(const char* text) const { output += text; return *this; }
    mutable std::string output;
};
extern UART* g_uart1;
