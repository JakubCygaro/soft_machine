#include "components/LogicCable.hpp"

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
}
machine::actor::Actor<void> LogicCable::poll(machine::Mctx ctx)
{
}
bool LogicCable::check_point_collision(const ::Vector2& point) const
{
}
const char*
LogicCable::marshall_to_xml_name() const noexcept
{
}

}
