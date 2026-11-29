#include "components/LogicGate.hpp"
#include "machine/MachineErrors.hpp"
namespace components {
LogicGate::LogicGate(std::string name, GateType type)
    : OComponent::OComponent(name)
    , m_type { type }
{
}

void LogicGate::draw()
{
}
void LogicGate::update()
{
}

std::any LogicGate::on_incoming_connection(
    std::string_view n,
    const machine::Connection*,
    std::any)
{
    if (a.empty() && n != b)
        a = n;
    else if (b.empty() && n != a)
        b = n;
    else
        throw machine::errs::connection_rejected(
            get_name(),
            std::format("All logic gate inputs (a & b) taken"));
    return nullptr;
}
std::any LogicGate::on_outcoming_connection(
    std::string_view n,
    const machine::Connection*,
    std::any)
{
    if (q.empty())
        q = n;
    else
        throw machine::errs::connection_rejected(
            get_name(),
            std::format("All logic gate outputs (q) taken"));
    return nullptr;
}
void LogicGate::on_incoming_connection_dropped(std::string_view n)
{
    if (n == a)
        a.clear();
    if (n == b)
        a.clear();
}
void LogicGate::on_outcoming_connection_dropped(std::string_view n)
{
    if(n == q) q.clear();
}
machine::actor::Actor<void> LogicGate::poll(machine::Mctx mctx)
{
    while (1) {
        co_await mctx.pause();
    }
}

std::unique_ptr<game::Editor> LogicGate::get_editor_object()
{

    return OComponent::get_editor_object();
}

const char*
LogicGate::marshall_to_xml_name() const noexcept
{
    return "lgate";
}
void LogicGate::marshall_to_xml(pugi::xml_node&) const noexcept
{
}
}
