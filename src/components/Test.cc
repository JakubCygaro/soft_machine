#include "components/Test.hpp"
#include <print>
namespace components {
TestComponent::TestComponent(std::string name)
    : OComponent(name)
{
}
void TestComponent::draw()
{
    ::DrawRectangleRec(
        m_bounds,
        TestComponent::BODY_COLOR);
}
void TestComponent::update() { }
void TestComponent::on_input() { }
machine::actor::Actor<void> TestComponent::poll(machine::Mctx ctx)
{
    while (true) {
        std::println("[TEST] Trying to sleep for a second (1000 milliseconds)");
        const auto late = co_await ctx.sleep(std::chrono::milliseconds(1000));
        std::println("[TEST] awoke {} late",
            std::chrono::duration_cast<std::chrono::milliseconds>(late));
    }
}

std::unique_ptr<game::Editor> TestComponent::get_editor_object()
{
    return OComponent::get_editor_object();
}

const char*
TestComponent::marshall_to_xml_name() const noexcept
{
    return "test-comp";
}
}
