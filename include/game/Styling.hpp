#pragma once

#include "game/Editable.hpp"
#include "game/XmlMarshalling.hpp"
#include "s7.h"
#include "scheme/Scheme.hpp"
#include <memory>
#include <optional>
#include <raylib.h>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
namespace game {
class StylingContext;
struct Stylable {
    virtual ~Stylable();
    virtual void notify_after_styling() = 0;
    virtual void set_pos(const ::Vector2&) = 0;
    virtual ::Vector2 get_pos() const = 0;
    virtual void set_size(const ::Vector2&) = 0;
    virtual ::Vector2 get_size() const = 0;
    virtual ::Rectangle get_bounds() const = 0;
    virtual const std::string& get_name() const = 0;
};

struct FontData {
    float size { };
    int spacing { };
};
struct RelativePos {
    std::string rel_to { };
    enum class Side {
        Top,
        Right,
        Bottom,
        Left,
    } side { };
    float distance { };
};

struct AsStylingParameter {
    virtual ~AsStylingParameter();
    virtual std::string to_value_string() = 0;
};

using StylingParameter = std::variant<
    int,
    float,
    double,
    std::shared_ptr<AsStylingParameter>,
    std::string>;

class StyleSchemeWrap : public scheme::SchemeWrap<StyleSchemeWrap> {
public:
    void init(::s7_scheme*);
    virtual ~StyleSchemeWrap() = default;
};

class StyleBuilder;

class Style : public Editable {
public:
    static constexpr std::string_view ABS_POS_NODE = "abs-pos";
    // static constexpr std::string_view ABS_POS_NODE = "abs-pos";
public:
    using shared_ptr_t = std::shared_ptr<Style>;
    using custom_parameters_t = std::unordered_map<std::string, StylingParameter>;

private:
    friend class StyleBuilder;
    friend class StyleSchemeWrap;
    custom_parameters_t custom_parameters { };
    std::string m_font_name;
    ::Font m_font;
    FontData m_fontd;

    StylingContext* m_sctx = nullptr;
    Stylable* m_styllable = nullptr;

    // std::vector<std::string> dependencies { };
    std::optional<::Vector2> m_position { };
    std::optional<RelativePos> m_rel_pos;
    std::optional<::Vector2> m_size { };
    std::optional<std::string> m_lisp { };
    bool m_override_abs_pos = true;
    bool m_should_rebuild_dep = false;
    Style();

public:
    struct xml_node_rep {
        struct font_node {
            struct attrs {
                float size;
                std::optional<int> spacing;
            };
            static Result<std::runtime_error, font_node>
            parse_xml(pugi::xml_text txt);

            std::string font_name;
            xml::Attribute<attrs> attrs;
        } font;
        struct custom_node {
            custom_parameters_t params { };
            auto unmarshall_self(const pugi::xml_node& n)
                -> Result<std::runtime_error, Unit>;
        } custom;
        struct abs_pos_node {
            struct attrs {
                float x { }, y { };
            };
            xml::Attribute<attrs> attrs;
        };
        struct rel_pos_node {
            struct attrs {
                std::string rel;
                RelativePos::Side side;
                float distance;
            };
            xml::Attribute<attrs> attrs;
        };
        struct size_node {
            struct attrs {
                float width { }, height { };
            };
            xml::Attribute<attrs> attrs;
        };
    };

public:
    static Result<std::runtime_error, Style> from_xml(pugi::xml_node&);
    Style(Style&) = delete;
    Style& operator=(Style&) = delete;
    Style(Style&&);
    Style& operator=(Style&&);
    ~Style();

    const ::Font& get_font() const;
    const FontData& get_font_data() const;
    std::optional<const ::Vector2&> get_position() const;
    std::optional<const ::Vector2&> get_size() const;

    std::optional<const StylingParameter&> get_styling_param(const std::string&) const;
    template <class T>
    inline std::optional<const T*>
    get_styling_param_as(const std::string& name) const
    {
        if (!custom_parameters.contains(name))
            return std::nullopt;
        const auto& param = custom_parameters.at(name);
        if constexpr (requires(T t, StylingParameter sp) {
                          sp = t;
                      }) {
            if (std::holds_alternative<T>(param)) {
                return std::get_if<T>(&param);
            }
        } else if (std::holds_alternative<std::shared_ptr<AsStylingParameter>>(param)) {
            return dynamic_cast<T*>(
                std::get<std::shared_ptr<AsStylingParameter>>(param)
                    .get());
        }

        return std::nullopt;
    }

    // used to apply the styling on a Stylable object
    auto style(StylingContext*, Stylable*) -> void;
    // auto get_dependencies() -> const std::vector<std::string>&;
    auto should_rebuild_dep_graph() -> bool;

    const char*
    marshall_to_xml_name() const noexcept;
    void
    marshall_to_xml(pugi::xml_node&) const noexcept;

private:
    inline static Style* s_instance;
    static void set_current_instance(Style* s);
    static void clear_current_instance();

public:
    static void instance_set_abs_pos(::Vector2);
    static ::Vector2
    instance_get_abs_pos(std::optional<const std::string&> other = std::nullopt);
    static void instance_set_rel_pos(RelativePos);
    static std::optional<const RelativePos&> instance_get_rel_pos();
    static bool instance_exists(const std::string&);
    // nullopt means _this_ is queried
    static bool instance_is_component(std::optional<const std::string&> = std::nullopt);
    // nullopt means _this_ is queried
    static bool instance_is_connection(std::optional<const std::string&> = std::nullopt);
    static void instance_set_font_size(float);
    static float
        instance_get_font_size(std::optional<const std::string&> = std::nullopt);
    static void instance_set_font(const std::string&);
    static const std::string&
        instance_get_font(std::optional<const std::string&> = std::nullopt);
    static void instance_set_param(const std::string&, StylingParameter);
    static std::optional<StylingParameter>
    instance_get_param(const std::string&,
        std::optional<const std::string&> = std::nullopt);
    virtual std::unique_ptr<Editor> get_editor_object() override;
};

class StyleBuilder {
private:
    Style m_style;

public:
    StyleBuilder();
    StyleBuilder(StyleBuilder&) = delete;
    StyleBuilder& operator=(StyleBuilder&) = delete;
    StyleBuilder(StyleBuilder&&);
    StyleBuilder& operator=(StyleBuilder&&);
    ~StyleBuilder();

    StyleBuilder& with_font(::Font);
    StyleBuilder& with_font_data(FontData);
    StyleBuilder& with_custom_param(const std::string&, StylingParameter&&);
    Style build_style() &&;
};

}
