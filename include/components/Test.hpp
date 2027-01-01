#pragma once
#include "components/GameGraphElements.hpp"

namespace components {

// this is a special testing component
class TestComponent : public components::OComponent {
public:
    inline static const ::Color BODY_COLOR = ::BROWN;

public:
    TestComponent(std::string name);
    TestComponent(const TestComponent&) = delete;
    TestComponent& operator=(const TestComponent&) = delete;
    TestComponent(TestComponent&& o) = default;
    TestComponent& operator=(TestComponent&& o) = default;
    virtual ~TestComponent() = default;

    virtual void draw() override;
    virtual void update() override;
    virtual void on_input() override;
    virtual machine::actor::Actor<void> poll(machine::Mctx) override;

    virtual std::unique_ptr<game::Editor> get_editor_object() override;

    virtual const char*
    marshall_to_xml_name() const noexcept override;
};

}
