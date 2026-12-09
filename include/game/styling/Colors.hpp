#pragma once

#include <cstdint>
#include <raylib.h>
namespace game::styling {
struct WColor {
    union {
        ::Color col;
        std::int32_t i32 { };
        std::int8_t parts[4];
    };
    using parts_t = decltype(parts);
    WColor() = default;
    WColor(::Color);
    WColor(std::int32_t);
    operator const ::Color&() const;
    operator const ::int32_t&() const;
    operator const parts_t&() const;
};
::Color int_to_color(const int32_t&);
int32_t color_to_int(const ::Color&);
}
