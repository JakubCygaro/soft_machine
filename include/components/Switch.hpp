#pragma once
#include "components/AutoMoveD.hpp"
#include "components/GameGraphElements.hpp"
#include "facelift/Fl.hpp"

namespace components {

class Switch : public components::OComponent {
public:

    inline static const ::Color BODY_COLOR = ::GRAY;
    inline static const ::Color SCREEN_COLOR = ::BLACK;

private:
    struct data {
        std::optional<int> val { std::nullopt };
        std::string val_rep { };
    };
    AutoMoveD<data> m_d { };

public:
    Switch(std::string name);
    Switch(const Switch&) = delete;
    Switch& operator=(const Switch&) = delete;
    Switch(Switch&& o) = default;
    Switch& operator=(Switch&& o) = default;
    virtual ~Switch() = default;

    virtual void draw() override;
    virtual void update() override;
    virtual machine::actor::Actor<void> poll(machine::Mctx) override;

    // virtual void notify_after_styling() override;
    // virtual std::unique_ptr<game::Editor> get_editor_object() override;

    // virtual void set_size(const ::Vector2&);
    virtual const char*
    marshall_to_xml_name() const noexcept override;
    virtual void
    marshall_to_xml(pugi::xml_node&) const noexcept override;
};

}
