#pragma once
#include "components/GameGraphElements.hpp"
namespace components {
class LogicGate : public components::OComponent {
public:
    enum class GateType {
        Not,
        And,
        Or,
        NAnd,
        NOr,
        XOr,
        XNor,
    };

private:
    GateType m_type { }, m_prev_type { };
    std::string a { }, b { }, q { };
    bool a_set { }, b_set { }, q_set { };

public:
    LogicGate(std::string, GateType);
    LogicGate(const LogicGate&) = delete;
    LogicGate& operator=(const LogicGate&) = delete;
    LogicGate(LogicGate&&) = default;
    LogicGate& operator=(LogicGate&&) = default;
    virtual ~LogicGate() = default;

    virtual void draw() override;
    virtual void update() override;
    // virtual void on_input() override;

    virtual std::any on_incoming_connection(
        std::string_view,
        const machine::Connection*,
        std::any conn_msg) override;
    virtual std::any on_outcoming_connection(
        std::string_view,
        const machine::Connection*,
        std::any) override;
    virtual void on_incoming_connection_dropped(
        std::string_view) override;
    virtual void on_outcoming_connection_dropped(
        std::string_view) override;
    virtual machine::actor::Actor<void> poll(machine::Mctx) override;

    virtual std::unique_ptr<game::Editor> get_editor_object() override;
    void set_gate_type(GateType);
    const GateType& get_gate_type() const;
    const std::string_view get_a() const;
    const std::string_view get_b() const;
    const std::string_view get_q() const;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
    virtual void
    marshall_to_xml(pugi::xml_node&) const noexcept override;

private:
    machine::actor::Actor<void> process(machine::Mctx);
};
}
