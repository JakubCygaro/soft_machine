#pragma once
#include "components/Passthrough.hpp"

namespace components {
class Oneway : public components::Passthrough {
public:
    Oneway(
        std::string,
        machine::Component*,
        machine::Component*,
        std::string,
        std::string);
    Oneway(const Oneway&) = delete;
    Oneway& operator=(const Oneway&) = delete;
    Oneway(Oneway&&) = default;
    Oneway& operator=(Oneway&&) = default;
    virtual ~Oneway() = default;
    virtual const char*
    marshall_to_xml_name() const noexcept override;
};
}
