#pragma once

#include "components/GameGraphElements.hpp"
#include "game/walkers/WalkerGraphContext.hpp"
#include "machine/Actor.hpp"
#include "machine/MachineContext.hpp"
#include <optional>
namespace {
namespace actor = machine::actor;
}
namespace game::walkers {
class Walker : public components::OComponent {
    std::optional<WalkerGraphContext> m_w_ctx;

public:
    explicit Walker(WalkerGraphContext&&);
    virtual actor::Actor<void> poll(machine::MachineContext);
};
}
