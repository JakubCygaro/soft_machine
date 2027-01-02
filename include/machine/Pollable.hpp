#ifndef POLLABLE_HPP
#define POLLABLE_HPP
#include "machine/Actor.hpp"
#include "machine/MachineContext.hpp"
#include <expected>
#include <optional>
namespace machine {

class Pollable {
    using sync_t = MachineContext::Sync;
    enum class SyncWakeError {
        NoSyncPending,
        PollableNotSuspended,
    };
    std::optional<sync_t> m_sync;

public:
    virtual actor::Actor<void> poll(MachineContext) = 0;
    // Begin a sync within the Pollable object:
    // SyncHandle is an awaiter that upon awaiting will suspend the Actor
    // untill the same object callse sync_wake() in some other method.
    auto sync_wait(MachineContext) -> SyncHandle;
    // Wake the paused Actor that is awaiting a SyncHandle returned from sync_wait
    auto sync_wake() -> std::expected<void, SyncWakeError>;
    // Whether a call to sync_wait has happened
    auto has_sync() const -> bool;
    // Whether the Actor is currently awaiting on a SyncHandle
    auto is_poll_syncing() const -> bool;
};
}
#endif
