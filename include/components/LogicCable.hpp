#pragma once

#include "components/GameGraphElements.hpp"
#include "components/LogicGateUtils.hpp"
namespace components {
class LogicCable : public components::OConnection {
private:
    ::Color m_color { ::BLACK };
    logic::ConnectAs m_connass { };

public:
    LogicCable(
        std::string name,
        machine::Component* a,
        machine::Component* b,
        std::string in,
        std::string out,
        components::logic::ConnectAs);
    LogicCable(const LogicCable&) = delete;
    LogicCable& operator=(const LogicCable&) = delete;
    LogicCable(LogicCable&&) = default;
    LogicCable& operator=(LogicCable&&) = default;
    virtual ~LogicCable() = default;
    virtual void draw() override;
    virtual machine::actor::Actor<void> poll(machine::Mctx ctx) override;

    virtual bool check_point_collision(const ::Vector2& point) const override;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
    // virtual void
    // marshall_to_xml(pugi::xml_node&) const noexcept override;
};
}
