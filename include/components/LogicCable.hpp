#pragma once

#include "components/GameGraphElements.hpp"
#include "components/LogicGateUtils.hpp"
#include "game/styling/Colors.hpp"
#include <raylib.h>

namespace components {
class LogicCable : public components::OConnection {
public:
    inline static const game::styling::WColor UP_COLOR = ::BLUE;
    inline static const game::styling::WColor DOWN_COLOR = ::BLACK;

private:
    logic::ConnectAs m_connass { };
    bool m_set { false };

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
    virtual std::pair<std::any, std::function<void(std::any)>>
    on_connecting_to_end() override;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
    virtual void
    marshall_to_xml(pugi::xml_node&) const noexcept override;
};
}
