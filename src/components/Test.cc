#include "components/Test.hpp"
#include <iostream>
#include <print>
#include <random>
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
    auto rng = std::default_random_engine{};
    while (true) {
        const auto sleep_for = std::chrono::milliseconds(
                rng() % 5000);
        std::println("[TEST] Trying to sleep for {}", sleep_for);
        std::flush(std::cout);
        const auto late = co_await ctx.sleep(sleep_for);
        std::println("[TEST] awoke {} late",
            std::chrono::duration_cast<std::chrono::milliseconds>(late));
        std::flush(std::cout);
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
