#include "components/LogicGate.hpp"
#include "common/Ray.hpp"
#include "common/reflect/Enum.hpp"
#include "components/LogicGateUtils.hpp"
#include "machine/MachineErrors.hpp"
#include <iostream>
#include <ostream>
#include <print>
#include <raylib.h>
namespace components {
LogicGate::LogicGate(std::string name, GateType type)
    : OComponent::OComponent(name)
    , m_type { type }
{
}

void LogicGate::draw()
{
    const auto& s = get_style();
    const auto& fd = s->get_font_data();
    ::DrawRectangleRec(m_bounds, ::YELLOW);
    ::DrawTextEx(
        s->get_font(),
        common::reflect::enum_to_string(m_type).c_str(),
        common::ray::text_centered_at(
            common::ray::rec_center(m_bounds),
            ::MeasureTextEx(
                s->get_font(),
                common::reflect::enum_to_string(m_type).c_str(),
                fd.size,
                fd.spacing)),
        fd.size,
        fd.spacing,
        ::BLACK);
}
void LogicGate::update()
{
}

std::any LogicGate::on_incoming_connection(
    std::string_view n,
    const machine::Connection*,
    std::any msg)
{
    logic::ConnectAs connect_as;
    if (msg.type() == typeid(logic::ConnectAs))
        connect_as = std::any_cast<logic::ConnectAs>(connect_as);
    else if (a.empty())
        connect_as = logic::ConnectAs::A;
    else if (b.empty())
        connect_as = logic::ConnectAs::B;
    else
        throw machine::errs::connection_rejected(
            get_name(),
            std::format("All logic gate inputs (a & b) taken"));
    switch (connect_as) {
    case logic::ConnectAs::A:
        std::println("a = ", n);
        a = std::string(n);
        break;
    case logic::ConnectAs::B:
        std::println("b = ", n);
        b = std::string(n);
        break;
    }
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
    if (n == q)
        q.clear();
}
void LogicGate::set_gate_type(GateType t)
{
    m_type = t;
}
const LogicGate::GateType&
LogicGate::get_gate_type() const
{
    return m_type;
}
const std::string_view LogicGate::get_a() const
{
    return a;
}
const std::string_view LogicGate::get_b() const
{
    return b;
}
const std::string_view LogicGate::get_q() const
{
    return q;
}
machine::actor::Actor<void> LogicGate::poll(machine::Mctx mctx)
{
    while (1) {
        // const auto sm = mctx.recv();
        const auto [s, m] = co_await mctx.recv();
        // auto& [s, m] = (*sm);
        const auto val = logic::is_high(m);
        std::println("[ {} {} ]", s, val);
        if (s == a)
            a_set = val;
        if (s == b && m_type != GateType::Not)
            b_set = val;
        // if (sm) {
        // } else {
        //
        // }
        std::println("[ A: {} B: {} ]", a, b);
        std::println("[ A: {} B: {} ]", a_set, b_set);
        std::flush(std::cout);
        co_await process(mctx);
    }
}
machine::actor::Actor<void>
LogicGate::process(machine::Mctx mctx)
{
    using enum GateType;
    switch (m_type) {
    case And: {
        q_set = a_set && b_set;
    } break;
    case NAnd: {
        q_set = !(a_set && b_set);
    } break;
    case Or: {
        q_set = a_set || b_set;
    } break;
    case NOr: {
        q_set = !(a_set || b_set);
    } break;
    case XOr: {
        q_set = (a_set ^ b_set);
    } break;
    case XNor: {
        q_set = !(a_set ^ b_set);
    } break;
    case Not: {
        q_set = !(a_set);
    } break;
    }
    std::println("q_set: {}", q_set);
    co_await mctx.send(q, q_set);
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
void LogicGate::marshall_to_xml(pugi::xml_node& self) const noexcept
{
    self.append_attribute("type").set_value(
        common::reflect::enum_to_string(m_type));
    OComponent::marshall_to_xml(self);
}
}
