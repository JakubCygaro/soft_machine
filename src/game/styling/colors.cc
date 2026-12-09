#include "game/styling/Colors.hpp"
namespace game::styling {
WColor::WColor(::Color c)
    : col(c)
{
}
WColor::WColor(std::int32_t i)
    : i32(i)
{
}
WColor::operator const ::Color&() const
{
    return col;
}
WColor::operator const ::int32_t&() const
{
    return i32;
}
WColor::operator const parts_t&() const
{
    return parts;
}
::Color int_to_color(const int32_t& i)
{
    ::Color ret { };
    ret.a = 0xff & i;
    ret.b = (0xff << 8) & i;
    ret.g = (0xff << 16) & i;
    ret.r = (0xff << 24) & i;
    return ret;
}
int32_t color_to_int(const ::Color& c)
{
    int32_t ret { };
    ret |= c.r;
    ret <<= 8;
    ret |= c.g;
    ret <<= 8;
    ret |= c.b;
    ret <<= 8;
    ret |= c.a;
    return ret;
}
}
