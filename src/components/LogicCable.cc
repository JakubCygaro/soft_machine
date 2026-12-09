#include "components/LogicCable.hpp"
#include "common/reflect/Enum.hpp"
#include <raylib.h>

namespace components {
LogicCable::LogicCable(
    std::string name,
    machine::Component* a,
    machine::Component* b,
    std::string in,
    std::string out,
    components::logic::ConnectAs connass)
    : components::OConnection(name, a, b, in, out)
    , m_connass { connass }
{
}
void LogicCable::draw()
{
    ::DrawLineEx(m_start_pos,
        m_end_pos,
        5,
        m_set ? UP_COLOR : DOWN_COLOR);
}
machine::actor::Actor<void>
LogicCable::poll(machine::Mctx ctx)
{
    while (true) {
        auto [s, m] = co_await ctx.recv();
        if (s == in)
            co_await ctx.send(out, std::move(m));
        else
            co_await ctx.send(in, std::move(m));
        m_set = logic::is_high(m);
    }
}
bool LogicCable::check_point_collision(const ::Vector2& point) const
{
    return ::CheckCollisionPointLine(point, m_start_pos, m_end_pos, 5);
}
std::pair<std::any, std::function<void(std::any)>>
LogicCable::on_connecting_to_end()
{
    return { std::any { m_connass }, [](auto) { return nullptr; } };
}
const char*
LogicCable::marshall_to_xml_name() const noexcept
{
    return "logiccable";
}
void LogicCable::marshall_to_xml(pugi::xml_node& self) const noexcept
{
    self.append_attribute("as").set_value(
        common::reflect::enum_to_string(m_connass));
    OConnection::marshall_to_xml(self);
}
}
