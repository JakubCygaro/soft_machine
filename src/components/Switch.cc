#include "components/Switch.hpp"
#include "common/Ray.hpp"
#include "components/LogicGateUtils.hpp"
#include "game/styling/Colors.hpp"
namespace components {
Switch::Switch(std::string name)
    : components::OComponent(name)
{
}

void Switch::draw()
{
    constexpr auto txt = "SWITCH";
    const auto& s = get_style();
    const auto body_c = s->get_styling_param_as<int>("body-color")
                            .transform([](const int* i) {
                                return game::styling::int_to_color(*i);
                            })
                            .value_or(BODY_COLOR);
    const auto& fd = s->get_font_data();
    ::DrawRectangleRec(m_bounds, body_c);
    const auto col = common::ray::rec_centered_at(
        ::Rectangle {
            .x = 0,
            .y = 0,
            .width = m_bounds.width * 0.8f,
            .height = m_bounds.height * 0.8f,
        },
        common::ray::rec_center(m_bounds));
    ::DrawRectangleRec(
        col,
        m_state == State::Down ? ::BLACK
                               : ::BLUE);
    ::DrawTextEx(
        s->get_font(),
        txt,
        common::ray::text_centered_at(
            common::ray::rec_center(m_bounds),
            ::MeasureTextEx(
                s->get_font(),
                txt,
                fd.size,
                fd.spacing)),
        fd.size,
        fd.spacing,
        ::BLACK);
}
void Switch::update() { }
void Switch::on_input()
{
    if (::IsMouseButtonReleased(::MOUSE_BUTTON_LEFT)) {
        switch (m_state) {
        case State::Down:
            m_state = State::IntoUp;
            break;
        case State::Up:
            m_state = State::IntoDown;
            break;
        default:
            break;
        };
    }
}
machine::actor::Actor<void> Switch::poll(machine::Mctx mctx)
{
    while (1) {
        switch (m_state) {
        case State::IntoDown:
            m_state = State::Down;
            co_await mctx.broadcast(logic::SIGNAL_LOW);
            break;
        case State::IntoUp:
            m_state = State::Up;
            co_await mctx.broadcast(logic::SIGNAL_HIGH);
            break;
        default:
            break;
        };
        co_await mctx.pause();
    }
}

std::unique_ptr<game::Editor> Switch::get_editor_object()
{
    auto comp_edit = OComponent::get_editor_object();
    return game::LambdaEditor::make([=,
                                        this,
                                        comp_edit = std::move(comp_edit)] mutable
                                        -> bool {
        bool flag = false;
        flag |= comp_edit->draw_update();
        return flag;
    });
}

const char*
Switch::marshall_to_xml_name() const noexcept
{
    return "switch";
}
// void Switch::marshall_to_xml(pugi::xml_node&) const noexcept
// {
// }

}
