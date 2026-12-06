#include "components/Oneway.hpp"

namespace components {
Oneway::Oneway(
    std::string name,
    machine::Component* a,
    machine::Component* b,
    std::string in,
    std::string out)
    : components::Passthrough(name, a, b, in, out, true)
{
}
const char*
Oneway::marshall_to_xml_name() const noexcept
{
    return "oneway";
}
}
