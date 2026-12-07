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
    consteval auto _get_enum_names(std::meta::info enum) -> auto
    {
        using namespace std::meta;
        std::vector<std::pair<std::string, typename[:enum:]>> ret;
        static auto enumerators = std::define_static_array(enumerators_of(enum));
        for (auto enumerator : enumerators) {
            ret.push({ .first = std::define_static_string(identifier_of(enumerator)),
                .second = [:enumerator:] });
        }
        return std::define_static_array(ret);
    }
}
#endif
template <class E>
#ifndef CLANGD_SKIP
    requires(std::meta::is_enum_type(^^E))
#endif
constexpr const std::vector<std::pair<std::string, E>>&
get_enum_names()
#ifndef CLANGD_SKIP
{
    constexpr static std::vector<std::pair<std::string, E>> ret = _get_enum_names(^^E);
    return ret;
}
#else
{
    constexpr static std::vector<std::pair<std::string, E>> ret { };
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
