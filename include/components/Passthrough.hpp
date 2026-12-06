#pragma once
#include "components/GameGraphElements.hpp"

namespace components {
class Passthrough : public components::OConnection {
private:
    ::Color m_color { ::BLACK };
    bool m_one_way;

public:
    Passthrough(
        std::string name,
        machine::Component* a,
        machine::Component* b,
        std::string in,
        std::string out,
        bool one_way = false);
    Passthrough(const Passthrough&) = delete;
    Passthrough& operator=(const Passthrough&) = delete;
    Passthrough(Passthrough&& o);
    Passthrough& operator=(Passthrough&& o);
    virtual ~Passthrough();
    virtual void draw() override;
    virtual machine::actor::Actor<void> poll(machine::Mctx ctx) override;

    virtual bool check_point_collision(const ::Vector2& point) const override;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
    // virtual void
    // marshall_to_xml(pugi::xml_node&) const noexcept override;
};
}
