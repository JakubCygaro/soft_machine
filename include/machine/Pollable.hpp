#ifndef POLLABLE_HPP
#define POLLABLE_HPP
#include "machine/Actor.hpp"
#include "machine/MachineContext.hpp"
namespace machine {

class Pollable {
    // some sort of handle to the sync object here, preferably an std::optional wrap
public:
    virtual actor::Actor<void> poll(MachineContext) = 0;
    // Sync sync(MachineContext) -> a method for syncing the poll object
    // that is awaitable but preferably is not a method overt the MachineContext
    // but instead only consumes it and creates the Sync in an opaque way
    // 
    // void sync_wake() -> a method for the non-poll part of the object to manually
    // wake the poll part
};
}
#endif
