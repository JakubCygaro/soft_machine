#pragma once

#include <exception>
#include <string>
#include <string_view>
namespace machine::errs {
class connection_rejected : public std::exception {
protected:
    std::string m_msg;
    std::string m_who;

public:
    explicit connection_rejected(
        const std::string_view who,
        const std::string_view reason);
    explicit connection_rejected(
        const std::string& who,
        const std::string& reason);
    virtual ~connection_rejected() noexcept = default;
    virtual const char* what() const noexcept;
    virtual const std::string_view what_sv() const noexcept;
    virtual const std::string_view who() const noexcept;
};
}
