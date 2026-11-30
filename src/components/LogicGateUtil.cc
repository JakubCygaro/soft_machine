#include <any>
#include <components/LogicGateUtils.hpp>

namespace components::logic {
bool is_high(const std::any& a)
{
    if (!a.has_value())
        return false;
    if (a.type() == typeid(int)) {
        return std::any_cast<int>(a) != 0;
    } else if (a.type() == typeid(bool)) {
        return std::any_cast<bool>(a);
    } else
        return true;
}
bool is_low(const std::any& a)
{
    return !is_high(a);
}
}
