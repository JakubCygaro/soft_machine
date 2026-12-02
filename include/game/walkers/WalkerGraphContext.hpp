#pragma once
#include "game/walkers/Scheduler.hpp"
#include "game/walkers/WalkerGraph.hpp"
#include "machine/MachineContext.hpp"
#include <any>
#include <vector>
namespace game::walkers {
class WalkerGraphContext : public machine::MachineContext {
private:
    shed::Scheduler* m_w_shed { nullptr };
    friend class WalkerGraph;

protected:
    WalkerGraphContext(std::uint32_t, shed::Scheduler*);

public:
    struct DynCall{};
    DynCall dynamic_call(const std::string&, const std::vector<std::any>&);
};
}
