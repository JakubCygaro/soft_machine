#include "machine/Pollable.hpp"

namespace machine {
auto Pollable::sync_wait(MachineContext mctx) -> SyncHandle
{
    // auto [synch, sync] = SyncHandle::create(mctx);
    m_sync = MachineContext::Sync(mctx);
    auto handle = SyncHandle(&(*m_sync));
    // m_sync_handle = std::move(synch);
    // return std::move(sync);
    return handle;
}
auto Pollable::sync_wake() -> std::expected<void, SyncWakeError>
{
    if (m_sync && !m_sync->is_suspended()) {
        return std::unexpected<SyncWakeError>(SyncWakeError::PollableNotSuspended);
    } else if (m_sync) {
        m_sync->wake();
        m_sync = std::nullopt;
        return std::expected<void, SyncWakeError>();
    }
    return std::unexpected<SyncWakeError>(SyncWakeError::NoSyncPending);
}
auto Pollable::has_sync() const -> bool
{
    return m_sync.has_value();
}
auto Pollable::is_poll_syncing() const -> bool
{
    return m_sync.has_value() && m_sync->is_suspended();
}
}
