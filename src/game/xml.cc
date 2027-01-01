#include "game/Xml.hpp"
#include "common/Result.hpp"
#include "components/Button.hpp"
#include "components/Clock.hpp"
#include "components/Cpu.hpp"
#include "components/Display.hpp"
#include "components/GameGraphElements.hpp"
#include "components/LogicCable.hpp"
#include "components/LogicGate.hpp"
#include "components/LogicGateUtils.hpp"
#include "components/Memory.hpp"
#include "components/Oneway.hpp"
#include "components/Passthrough.hpp"
#include "components/Repeater.hpp"
#include "components/Switch.hpp"
#include "components/Test.hpp"
#include "game/Preamble.hpp"
#include "game/StylingGraph.hpp"
#include "game/XmlMarshalling.hpp"
#include "game/resources/Resources.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
#include <raylib.h>
#include <string>
#include <system_error>
#include <type_traits>

namespace {
using err_t = std::runtime_error;
using ret_t = unit_result_t<err_t>;
using graph_t = game::graph_t;

std::optional<::Vector2>
get_position_node(pugi::xml_node& n)
{
    auto p_n = n.child("position");
    if (!p_n) {
        return std::nullopt;
    }
    if (auto v = game::xml::unmarshall_attributes<::Vector2>(p_n); v.isok()) {
        return { v.unwrap() };
    }
    return std::nullopt;
}

struct pos_node {
    struct attrs {
        float x, y;
    };
    game::xml::Attribute<attrs> attrs;
    inline ::Vector2 to_vec2() const noexcept
    {
        return ::Vector2 { attrs->x, attrs->y };
    }
};
struct common_conn_attr {
    std::string name, from, to;
};
struct size_attr {
    float width, height;
    inline ::Vector2 to_vec2() const noexcept
    {
        return { width, height };
    }
};
struct attach_attrs {
    std::string name;
    components::AttachPt at;
};
struct from_node {
    game::xml::Attribute<attach_attrs> attrs;
};
struct to_node {
    game::xml::Attribute<attach_attrs> attrs;
};

template <typename T>
struct build;

template <>
struct build<components::Passthrough> {
    Result<err_t, components::Passthrough*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct attach_attrs {
            std::string name;
            components::AttachPt at;
        };
        struct passth_node {
            from_node from;
            to_node to;
            struct attrs {
                std::string name;
                std::optional<components::LineType> ltype;
            };
            game::xml::Attribute<attrs> attrs;
        };
        passth_node passth;
        if (auto unm = game::xml::unmarshall_node<passth_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            passth = *unm;
        }
        auto p = mg.create_connection<components::Passthrough>(
            passth.attrs->name,
            passth.from.attrs->name,
            passth.to.attrs->name);
        p->set_from_attp(passth.from.attrs->at);
        p->set_to_attp(passth.to.attrs->at);
        p->set_line_type(
            passth.attrs->ltype.value_or(components::LineType::Straight));
        return Result<err_t, components::Passthrough*>::ok(p);
    }
};
template <>
struct build<components::Oneway> {
    Result<err_t, components::Oneway*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct onew_node {
            from_node from;
            to_node to;
            struct attrs {
                std::string name;
                std::optional<components::LineType> ltype;
            };
            game::xml::Attribute<attrs> attrs;
        };
        onew_node oneway;
        if (auto unm = game::xml::unmarshall_node<onew_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            oneway = *unm;
        }
        auto p = mg.create_connection<components::Oneway>(
            oneway.attrs->name,
            oneway.from.attrs->name,
            oneway.to.attrs->name);
        p->set_from_attp(oneway.from.attrs->at);
        p->set_to_attp(oneway.to.attrs->at);
        p->set_line_type(
            oneway.attrs->ltype.value_or(components::LineType::Straight));
        return Result<err_t, components::Oneway*>::ok(p);
    }
};
template <>
struct build<components::LogicCable> {
    Result<err_t, components::LogicCable*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct lcable_node {
            from_node from;
            to_node to;
            struct attrs {
                std::string name;
                std::optional<components::logic::ConnectAs> as;
                // std::optional<components::LineType> ltype;
            };
            game::xml::Attribute<attrs> attrs;
        };
        lcable_node lcable;
        if (auto unm = game::xml::unmarshall_node<lcable_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            lcable = *unm;
        }
        auto p = mg.create_connection<components::LogicCable>(
            lcable.attrs->name,
            lcable.from.attrs->name,
            lcable.to.attrs->name,
            lcable.attrs->as.value_or(components::logic::ConnectAs { }));
        p->set_from_attp(lcable.from.attrs->at);
        p->set_to_attp(lcable.to.attrs->at);
        // p->set_line_type(
        //     passth.attrs->ltype.value_or(components::LineType::Straight));
        return Result<err_t, components::LogicCable*>::ok(p);
    }
};

template <>
struct build<components::CPU> {
    Result<err_t, components::CPU*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct cpu_node {
            struct cpu_attrs {
                std::string name;
            };
            game::xml::Attribute<cpu_attrs> attrs;
            struct code_node {
                std::vector<components::CPU::Instruction*> insts { };
                auto unmarshall_self(const pugi::xml_node& n)
                    -> Result<std::runtime_error, Unit>
                {
                    for (auto ch : n.children()) {
                        auto res = components::CPU::instruction_from_xml(ch);
                        if (res.iserr())
                            return { res.unwrap_err() };
                        insts.push_back(res.unwrap());
                    }
                    return { unit() };
                }
            } code;
        };
        cpu_node cpu;
        if (auto unm = game::xml::unmarshall_node<cpu_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            cpu = unm.unwrap();
        }
        components::CPU::code_t inst { };
        std::for_each(cpu.code.insts.begin(), cpu.code.insts.end(), [&](auto i) {
            inst.push_back(std::shared_ptr<components::CPU::Instruction>(i));
        });
        auto p = mg.create_component<components::CPU>(
            cpu.attrs->name,
            std::move(inst));
        return { p };
    }
};
template <>
struct build<components::LogicGate> {
    Result<err_t, components::LogicGate*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct logic_node {
            struct attrs {
                std::string name;
                components::LogicGate::GateType ltype;
            };
            game::xml::Attribute<attrs> attrs;
        };
        logic_node lgate;
        if (auto unm = game::xml::unmarshall_node<logic_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            lgate = unm.unwrap();
        }
        auto p = mg.create_component<components::LogicGate>(
            lgate.attrs->name,
            lgate.attrs->ltype);
        return Result<err_t, components::LogicGate*>::ok(p);
    }
};
template <>
struct build<components::Memory> {
    struct mem_node {
        struct memset_node {
            components::Memory::mem_t mem;
            static Result<std::runtime_error, memset_node>
            parse_xml(pugi::xml_text txt) noexcept
            {
                if (auto memset = components::Memory::parse_memset_from_text(
                        txt.as_string());
                    memset.isok()) {
                    return { memset_node { memset.unwrap() } };
                } else {
                    return { memset.unwrap_err() };
                }
            }
        };
        memset_node memset;
        struct mem_attr {
            std::string name;
            components::Memory::Layout layout;
        };
        game::xml::Attribute<mem_attr> attrs;
    };
    Result<err_t, components::Memory*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        mem_node mem_n;
        if (auto unm = game::xml::unmarshall_node<mem_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            mem_n = unm.unwrap();
        }
        auto p = mg.create_component<components::Memory>(
            mem_n.attrs->name,
            std::move(mem_n.memset.mem));
        p->set_layout(mem_n.attrs->layout);
        return { p };
    }
};
template <>
struct build<components::Button> {
    Result<err_t, components::Button*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct button_node {
            struct attrs {
                std::string name;
            };
            game::xml::Attribute<attrs> attrs;
            struct val_node {
                struct attrs {
                    components::ValueMsgKind kind;
                };
                game::xml::Attribute<attrs> attrs;
                std::string text;
            } value;
        };
        button_node button;
        if (auto unm = game::xml::unmarshall_node<button_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            button = unm.unwrap();
        }
        std::any msg;
        if (auto parsed = components::parse_value_msg_kind(
                button.value.attrs->kind, button.value.text);
            parsed.iserr()) {
            return { parsed.unwrap_err() };
        } else {
            msg = parsed.unwrap();
        }
        auto p = mg.create_component<components::Button>(
            button.attrs->name,
            std::move(msg));
        return Result<err_t, components::Button*>::ok(p);
    }
};
template <>
struct build<components::Switch> {
    Result<err_t, components::Switch*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct switch_node {
            struct attrs {
                std::string name;
            };
            game::xml::Attribute<attrs> attrs;
        };
        switch_node swtch;
        if (auto unm = game::xml::unmarshall_node<switch_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            swtch = unm.unwrap();
        }
        auto p = mg.create_component<components::Switch>(
            swtch.attrs->name);
        return Result<err_t, components::Switch*>::ok(p);
    }
};
template <>
struct build<components::Display> {
    Result<err_t, components::Display*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct display_node {
            struct attrs {
                std::string name;
            };
            game::xml::Attribute<attrs> attrs;
        };
        display_node display;
        if (auto unm = game::xml::unmarshall_node<display_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            display = unm.unwrap();
        }
        auto p = mg.create_component<components::Display>(
            display.attrs->name);
        return Result<err_t, components::Display*>::ok(p);
    }
};
template <>
struct build<components::TestComponent> {
    Result<err_t, components::TestComponent*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct test_comp_node {
            struct attrs {
                std::string name;
            };
            game::xml::Attribute<attrs> attrs;
        };
        test_comp_node test_comp;
        if (auto unm = game::xml::unmarshall_node<test_comp_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            test_comp = unm.unwrap();
        }
        auto p = mg.create_component<components::TestComponent>(
            test_comp.attrs->name);
        return Result<err_t, components::TestComponent*>::ok(p);
    }
};
template <>
struct build<components::Repeater> {
    Result<err_t, components::Repeater*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct repeater_node {
            struct attrs {
                std::string name;
                std::optional<unsigned int> max_in;
                std::optional<unsigned int> max_out;
            };
            game::xml::Attribute<attrs> attrs;
        };
        repeater_node repeater;
        if (auto unm = game::xml::unmarshall_node<repeater_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            repeater = unm.unwrap();
        }
        auto p = mg.create_component<components::Repeater>(
            repeater.attrs->name,
            repeater.attrs->max_in,
            repeater.attrs->max_out);
        return Result<err_t, components::Repeater*>::ok(p);
    }
};
template <>
struct build<components::Clock> {
    Result<err_t, components::Clock*>
    operator()(graph_t& mg, pugi::xml_node& n) const noexcept
    {
        struct clock_node {
            struct attrs {
                std::string name;
                unsigned int count_to;
            };
            struct val_node {
                struct attrs {
                    components::ValueMsgKind kind;
                };
                game::xml::Attribute<attrs> attrs;
                std::string text;
            } value;
            game::xml::Attribute<attrs> attrs;
        };
        clock_node clock;
        if (auto unm = game::xml::unmarshall_node<clock_node>(n); unm.iserr()) {
            return { unm.unwrap_err() };
        } else {
            clock = unm.unwrap();
        }
        std::any msg;
        if (auto parsed = components::parse_value_msg_kind(
                clock.value.attrs->kind,
                clock.value.text);
            parsed.iserr()) {
            return { parsed.unwrap_err() };
        } else {
            msg = parsed.unwrap();
        }
        auto p = mg.create_component<components::Clock>(
            clock.attrs->name,
            std::move(msg),
            clock.attrs->count_to,
            game::resources::default_node_font_size());
        return Result<err_t, components::Clock*>::ok(p);
    }
};
template <typename T>
concept Buildable = requires() {
    sizeof(build<T>);
};
// This function reflects on the components namespace and then
// compares the name of parameter xml_node (lowercase) with classes
// defined in that namespace. If the name matches and a coresponding
// build<components::X> specialization exists then uses it to build
// that component from the xml_node.
//
// For example:
// components::CPU will match for a node named "cpu"
// and then build<components::CPU> will be instantiated and
// called as a functor
// build<components::CPU>()(graph_t&, pugi::xml_node&)
//
ret_t build_from_xml_node(graph_t& mg, pugi::xml_node& n)
#ifndef CLANGD_SKIP
{
    const char* raw_name = n.name();
    const std::string_view name(raw_name, std::strlen(raw_name));
    constexpr auto ctx = std::meta::access_context::current();
    constexpr auto components_ns = ^^::components;
    template for (constexpr auto mem : std::define_static_array(
                      std::meta::members_of(components_ns, ctx)))
    {
        constexpr auto mem_de = std::meta::dealias(mem);
        if constexpr (std::meta::is_type(mem_de)) {
            if constexpr (Buildable<typename[:mem_de:]>) {
                constexpr auto class_name = std::meta::identifier_of(
                    mem_de);
                const auto check = std::ranges::equal(
                    name,
                    class_name,
                    [](const auto& a, const auto& b) {
                        return std::tolower(a) == std::tolower(b);
                    });
                if (check) {
                    constexpr auto id = std::meta::display_string_of(mem_de);
                    // constexpr auto log = std::define_static_string(id);
                    auto res = build<typename[:mem_de:]>()(mg, n);
                    if (res.iserr())
                        return { res.unwrap_err() };
                    auto elem = res.unwrap();
                    if constexpr (
                        std::derived_from<components::OComponent, typename[:mem_de:]>) {
                        if (auto pos = get_position_node(n); pos) {
                            elem->set_pos(*pos);
                        }
                    }
                    if (auto stc = n.child("style"); stc) {
                        if (auto st = game::Style::from_xml(stc); st.iserr()) {
                            return { st.unwrap_err() };
                        } else {
                            auto style = std::make_shared<game::Style>(
                                st.unwrap());
                            mg.register_style(elem->get_name(), style);
                        }
                    }
                }
            }
        }
    }
    return { unit() };
}
#else
{
    (void)mg;
    (void)n;
    return { unit() };
}
#endif
}
namespace game {
Result<std::runtime_error, Unit>
populate_machine_from_xml(graph_t& mg, const std::string& xml)
{
    pugi::xml_document doc;
    pugi::xml_parse_result res = doc.load_string(xml.c_str());
    if (!res)
        return { std::runtime_error(res.description()) };
    auto graph_node = doc.child("graph");
    if (!graph_node)
        return { std::runtime_error(
            "graph node is not present in the xml schema") };
    for (auto elem : graph_node.children()) {
        auto res = build_from_xml_node(mg, elem);
        if (res.iserr()) {
            return { res.unwrap_err() };
        }
    }
    // mg.style_notify_all();
    return { unit() };
}
Result<std::runtime_error, std::string>
attribute_as_string(
    const pugi::xml_node& wait,
    const std::string& attribute)
{
    using err_t = std::runtime_error;
    auto on_a = wait.attribute(attribute);
    if (!on_a)
        return { err_t(std::format("'{}' attribute missing", attribute)) };
    auto on = on_a.as_string();
    if (!on)
        return { err_t("'{}' attribute is not a string") };
    return { std::string(on) };
}
}
