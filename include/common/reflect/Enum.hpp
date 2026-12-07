#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>
#ifndef CLANGD_SKIP
#include <meta>
#endif
namespace common::reflect {
#ifndef CLANGD_SKIP
namespace {
    // consteval auto _get_enum_names(std::meta::info enum) -> auto
    // {
    //     using namespace std::meta;
    //     std::vector<std::pair<std::string, typename[:enum:]>> ret;
    //     static auto enumerators = std::define_static_array(enumerators_of(enum));
    //     for (auto enumerator : enumerators) {
    //         ret.push({ .first = std::define_static_string(identifier_of(enumerator)),
    //             .second = [:enumerator:] });
    //     }
    //     return std::define_static_array(ret);
    // }
}
#endif
template <class E>
using names_t = std::vector<std::pair<std::string_view, E>>;

template <class E>
#ifndef CLANGD_SKIP
    requires(std::meta::is_enum_type(^^E))
#endif
constexpr const names_t<E>&
get_enum_names()
#ifndef CLANGD_SKIP
{
    using ret_t = std::vector<std::pair<std::string_view, E>>;
    // constexpr static std::vector<std::pair<std::string_view, E>> ret { };
    const static ret_t ret
        = [] constexpr -> auto {
        ret_t ret;
        using namespace std::meta;
        constexpr static auto enumerators
            = std::define_static_array(enumerators_of(^^E));
        template for (constexpr auto enumerator : enumerators)
        {
            constexpr static auto str
                = std::define_static_string(identifier_of(enumerator));
            constexpr const E en = [:enumerator:];
            std::pair<std::string_view, E> pair
                = { std::string_view { str }, en };
            ret.push_back(std::move(pair));
        }
        return ret;
    }();
    return ret;
}
#else
{
    using ret_t = std::vector<std::pair<std::string_view, E>>;
    static const ret_t ret = {};
    return ret;
}
#endif

template <typename E>
#ifndef CLANGD_SKIP
    requires(std::meta::is_enum_type(^^E))
#endif
constexpr std::string
enum_to_string(E e)
#ifndef CLANGD_SKIP
{
    constexpr static auto enumerators = std::define_static_array(enumerators_of(^^E));
    template for (constexpr auto enumerator : enumerators)
    {
        constexpr static auto iden = std::meta::identifier_of(enumerator);
        constexpr E val = [:enumerator:];
        if (e == val) {
            return std::string(iden);
        }
    }
    return "";
}
#else
{
    (void)e;
    return "";
}
#endif
template <typename E>
#ifndef CLANGD_SKIP
    requires(std::meta::is_enum_type(^^E))
#endif
constexpr const std::string_view
enum_to_string_view(E e)
#ifndef CLANGD_SKIP
{
    constexpr static auto enumerators = std::define_static_array(enumerators_of(^^E));
    template for (constexpr auto enumerator : enumerators)
    {
        constexpr static auto iden = std::meta::identifier_of(enumerator);
        constexpr E val = [:enumerator:];
        if (e == val) {
            return std::string_view(iden);
        }
    }
    return "";
}
#else
{
    (void)e;
    return "";
}
#endif

enum class MatchCase {
    IgnoreCase,
    ExactCase
};

template <typename E, MatchCase M = MatchCase::ExactCase>
#ifndef CLANGD_SKIP
    requires(std::meta::is_enum_type(^^E))
#endif
constexpr std::optional<E> string_to_enum(const std::string_view sv)
#ifndef CLANGD_SKIP
{
    constexpr static auto enumerators = std::define_static_array(enumerators_of(^^E));
    template for (constexpr auto enumerator : enumerators)
    {
        constexpr auto iden = std::meta::identifier_of(enumerator);
        if (std::ranges::equal(sv, iden, [](const auto& a, const auto& b) {
                if constexpr (M == MatchCase::IgnoreCase)
                    return std::tolower(a) == std::tolower(b);
                else
                    return a == b;
            })) {
            constexpr E val = [:enumerator:];
            return E(val);
        }
    }
    return std::nullopt;
}
#else
{
    (void)sv;
    return std::nullopt;
}
#endif

}
