#pragma once

#include "components/GameGraphElements.hpp"
#include "game/walkers/WalkerGraphContext.hpp"
#include "machine/Actor.hpp"
namespace {
    namespace actor = machine::actor;
}
namespace game::walkers {
class Walker : public components::OComponent {

public:
        // virtual actor::Actor<void> poll(WalkerGraphContext) ;
};
}
