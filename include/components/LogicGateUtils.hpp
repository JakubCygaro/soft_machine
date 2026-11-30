#pragma once

#include <any>
namespace components::logic {
inline constexpr int SIGNAL_HIGH = 1;
inline constexpr int SIGNAL_LOW = 0;
bool is_high(const std::any&);
bool is_low(const std::any&);

enum struct ConnectAs {
    A,
    B
};
}
