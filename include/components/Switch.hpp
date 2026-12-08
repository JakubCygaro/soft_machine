#pragma once
#include "components/GameGraphElements.hpp"

namespace components {

class Switch : public components::OComponent {
public:
    inline static const ::Color BODY_COLOR = ::MAGENTA;

private:
    enum class State {
        Up,
        IntoDown,
        Down,
        IntoUp,
    };
    State m_state { State::Down };

public:
    Switch(std::string name);
    Switch(const Switch&) = delete;
    Switch& operator=(const Switch&) = delete;
    Switch(Switch&& o) = default;
    Switch& operator=(Switch&& o) = default;
    virtual ~Switch() = default;

    virtual void draw() override;
    virtual void update() override;
    virtual void on_input() override;
    virtual machine::actor::Actor<void> poll(machine::Mctx) override;

    // virtual void notify_after_styling() override;
    virtual std::unique_ptr<game::Editor> get_editor_object() override;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
    // virtual void
    // marshall_to_xml(pugi::xml_node&) const noexcept override;
};

}
