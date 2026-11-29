#include "machine/MachineErrors.hpp"
namespace machine::errs {
connection_rejected::connection_rejected(
    const std::string_view who,
    const std::string_view reason)
    : m_msg { reason }
    , m_who { who }
{
}
connection_rejected::connection_rejected(
    const std::string& who,
    const std::string& reason)
    : m_msg { reason }
    , m_who { who }
{
}
const char* connection_rejected::what() const noexcept
{
    return m_msg.c_str();
}
const std::string_view connection_rejected::what_sv() const noexcept
{
    return m_msg;
}
const std::string_view connection_rejected::who() const noexcept
{
    return m_who;
}
}
