#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace GPIO {
enum class Port { A = 0, B = 1, C = 2, D = 3, F = 5 };
class pin {
public:
    pin(Port puerto, uint8_t numero, const char* label_arg = nullptr)
        : puerto_(puerto), numero_(numero)
    {
        if (puerto != Port::A && puerto != Port::B && puerto != Port::C
            && puerto != Port::D && puerto != Port::F)
            return;
        id_ = static_cast<char>('a' + static_cast<int>(puerto)) + std::to_string(numero);
        if (label_arg != nullptr)
            pin_label = std::string(label_arg).substr(0, 27);
    }
    Port puerto() const { return puerto_; }
    uint8_t numero() const { return numero_; }
    const char* id() const { return id_.c_str(); }
    const char* label() const { return pin_label.c_str(); }
    void set_output() const { ++sets; estado = true; }
    void reset_output() const { ++resets; estado = false; }
    void toggle() const { ++toggles; estado = !estado; }
    mutable unsigned sets = 0;
    mutable unsigned resets = 0;
    mutable unsigned toggles = 0;
    mutable bool estado = false;
private:
    Port puerto_;
    uint8_t numero_;
    std::string id_;
    std::string pin_label;
};
}
