#pragma once
#include "Pollable.hpp"
#include "machine/Actor.hpp"
#include "machine/Connection.hpp"
#include "machine/MachineErrors.hpp"
#include "machine/Message.hpp"
#include "machine/Preamble.hpp"
#include "machine/Scheduler.hpp"
#include <algorithm>
#include <concepts>
#include <cstdint>
#include <deque>
#include <format>
#include <list>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace machine {
template <
    std::derived_from<Component> Comp,
    std::derived_from<Connection> Conn>
class MachineGraph : public shed::Scheduler {
public:
    using elem_id_t = std::uint32_t;
    using comp_t = Comp;
    using conn_t = Conn;

private:
    std::list<std::shared_ptr<Comp>> m_comps { };
    std::unordered_map<elem_id_t, Comp*>
        m_comps_by_id { };
    std::list<std::shared_ptr<Conn>> m_conns { };
    std::unordered_map<elem_id_t, Conn*>
        m_conns_by_id { };
    std::unordered_map<Comp*, std::vector<Conn*>> m_incidents { };

protected:
    struct MessageSent {
        elem_id_t sender;
        message_t payload;
        shed::send_callback_t sender_callback;
    };

private:
    std::unordered_map<elem_id_t, shed::recv_callback_t> m_waiting { };

protected:
    struct Process {
        std::optional<actor::Actor<void>> actor;
        Pollable* pollable;
        std::deque<MessageSent> msgq { };
        std::optional<shed::recv_callback_t> awaiting_msg { };
        std::optional<shed::pause_callback_t> paused { };
        inline Process(
            Pollable* pollable)
            : actor { }
            , pollable { pollable }
        {
        }
        inline Process(const Process&) = delete;
        inline Process& operator=(const Process&) = delete;
        inline Process(Process&& o)
            : actor { std::move(o.actor) }
            , pollable { o.pollable }
            , msgq { std::move(msgq) }
            , awaiting_msg { std::move(awaiting_msg) }
            , paused { std::move(paused) }
        {
            o.pollable = nullptr;
        }
        inline Process& operator=(Process&& o)
        {
            actor = std::move(o.actor);
            msgq = std::move(o.msgq);
            awaiting_msg = std::move(o.awaiting_msg);
            paused = std::move(o.paused);
            pollable = o.pollable;
            o.pollable = nullptr;
            return *this;
        }
        inline ~Process()
        {
            pollable = nullptr;
        }
    };

private:
    std::unordered_map<elem_id_t, std::unique_ptr<Process>> m_procs { };
    std::deque<std::pair<elem_id_t, shed::pause_callback_t>> m_paused { };
    std::vector<elem_id_t> m_initial_resume { };
    std::unordered_map<std::string, elem_id_t> m_named_elements { };
    elem_id_t m_next_id { };

protected:
    inline MachineGraph() { }

public:
    inline static MachineGraph* create()
    {
        return new MachineGraph();
    }
    MachineGraph(const MachineGraph&) = delete;
    MachineGraph& operator=(const MachineGraph&) = delete;
    inline MachineGraph(MachineGraph&& o)
        : m_comps { std::move(o.m_comps) }
        , m_comps_by_id { std::move(o.m_comps_by_id) }
        , m_conns { std::move(o.m_conns) }
        , m_conns_by_id { std::move(o.m_conns_by_id) }
        , m_incidents { std::move(o.m_incidents) }
        , m_waiting { std::move(o.m_waiting) }
        , m_procs { std::move(o.m_procs) }
        , m_paused { std::move(o.m_paused) }
        , m_initial_resume { std::move(o.m_initial_resume) }
        , m_named_elements { std::move(o.m_named_elements) }
        , m_next_id { std::move(o.m_next_id) }
    {
    }
    inline MachineGraph& operator=(MachineGraph&& o)
    {
        m_comps = std::move(o.m_comps);
        m_comps_by_id = std::move(o.m_comps_by_id);
        m_conns = std::move(o.m_conns);
        m_conns_by_id = std::move(o.m_conns_by_id);
        m_waiting = std::move(o.m_waiting);
        m_procs = std::move(o.m_procs);
        m_paused = std::move(o.m_paused);
        m_incidents = std::move(o.m_incidents);
        m_initial_resume = std::move(o.m_initial_resume);
        m_named_elements = std::move(o.m_named_elements);
        m_next_id = std::move(o.m_next_id);
        return *this;
    }
    inline virtual ~MachineGraph()
    {
    }

private:
    // TODO: make this non-exhaustible at some point
    inline elem_id_t assign_id()
    {
        const auto id = m_next_id++;
        if (m_next_id == 0)
            throw std::runtime_error("machine graph element ID exhaustion");
        return id;
    }

protected:
private:
    template <std::derived_from<Pollable> T>
    inline void register_actor(std::uint32_t with_id, T* pollable)
    {
        using namespace std::placeholders;
        auto proc = std::make_unique<Process>(pollable);
        this->m_procs.emplace(
            std::make_pair(
                with_id,
                std::move(proc)));
        m_initial_resume.push_back(with_id);
    }

protected:
    virtual inline void on_create_connection(elem_id_t, Conn*) { }
    virtual inline void on_create_component(elem_id_t, Comp*) { }

public:
    template <std::derived_from<Conn> T, typename... Args>
    inline T* create_connection(
        std::string name,
        std::string from,
        std::string to,
        Args&&... ctor_args)
    {
        if (name.empty())
            throw std::runtime_error(
                std::format("attempted to create connection with empty name"));
        if (exists(name)) {
            throw std::runtime_error(
                std::format("'{}' connection already exists",
                    name));
        }
        if (!is_component(from))
            throw std::runtime_error(
                std::format("{} from component '{}' does not exist",
                    name, from));
        if (!is_component(to))
            throw std::runtime_error(
                std::format("{} to component '{}' does not exist",
                    name, to));

        auto* from_ptr = m_comps_by_id[name_to_id(from)];
        auto* to_ptr = m_comps_by_id[name_to_id(to)];
        std::shared_ptr<T> conn = nullptr;
        if constexpr (sizeof...(ctor_args) > 0) {
            conn = std::make_shared<T>(
                name,
                from_ptr,
                to_ptr,
                from,
                to,
                std::forward<Args>(ctor_args)...);
        } else {
            conn = std::make_shared<T>(name, from_ptr, to_ptr, from, to);
        }

        auto id = assign_id();
        m_conns_by_id[id] = conn.get();
        const auto add_incident = [&](Comp* c) {
            if (!m_incidents.contains(c)) {
                m_incidents[c] = { conn.get() };
            } else {
                m_incidents[c].push_back(conn.get());
            }
        };
        add_incident(to_ptr);
        add_incident(from_ptr);
        m_conns.push_back(conn);
        m_named_elements[name] = id;
        register_actor(id, conn.get());
        on_create_connection(id, conn.get());
        try {
            auto [data1, callbck1] = conn->on_connecting_to_start();
            callbck1(
                from_ptr->on_outcoming_connection(name, conn.get(), std::move(data1)));
            auto [data2, callbck2] = conn->on_connecting_to_end();
            callbck2(
                to_ptr->on_incoming_connection(name, conn.get(), std::move(data2)));
        } catch (const machine::errs::connection_rejected& cre) {
            on_removing_element(name, id, &cre);
            remove_connection(id);
            throw;
        } catch (...) {
            throw;
        }
        return conn.get();
    }

    template <std::derived_from<Comp> T, typename... Args>
    inline T* create_component(Args&&... ctor_args)
    {
        std::shared_ptr<T> comp = nullptr;
        if constexpr (sizeof...(ctor_args) > 0) {
            comp = std::make_shared<T>(std::forward<Args>(ctor_args)...);
        } else {
            comp = std::make_shared<T>();
        }
        const auto name = comp->get_name();
        if (name.empty()) {
            throw std::runtime_error("attempted to create a component with no name");
        }
        if (is_component(name)) {
            throw std::runtime_error("component already exists");
        }
        auto id = assign_id();
        m_comps_by_id[id] = comp.get();
        m_comps.push_back(comp);
        register_actor(id, comp.get());
        m_named_elements[name] = id;
        on_create_component(id, comp.get());
        return comp.get();
    }

protected:
    inline elem_id_t name_to_id(const std::string& name) const
    {
        return m_named_elements.at(name);
    }

private:
    inline void remove_connection(
        elem_id_t id, bool skip_incident = false)
    {
        Conn* conn = m_conns_by_id[id];
        if (const auto& s = conn->get_start()->get_name(); exists(s)) {
            m_comps_by_id[name_to_id(s)]
                ->on_outcoming_connection_dropped(s);
        }
        if (const auto& e = conn->get_end()->get_name(); exists(e)) {
            m_comps_by_id[name_to_id(e)]
                ->on_incoming_connection_dropped(e);
        }
        if (!skip_incident) {
            if (auto ai = get_incident_to(
                    conn->get_start()
                        ->get_name());
                ai) {
                incident_t* inc = *ai;
                std::erase_if(*inc, [](auto* c) {
                    return c == c;
                });
            }
            if (auto bi = get_incident_to(conn
                        ->get_end()
                        ->get_name());
                bi) {
                incident_t* inc = *bi;
                std::erase_if(*inc, [](auto* c) {
                    return c == c;
                });
            }
        }
        m_conns_by_id.erase(id);
        m_conns.erase(
            std::find_if(
                m_conns.begin(),
                m_conns.end(),
                [&](auto& c) {
                    return c.get() == conn;
                }));
    }
    inline void remove_component(elem_id_t id)
    {
        auto* comp = m_comps_by_id[id];
        if (auto inc = get_incident_to(id); inc) {
            for (auto* i : **inc) {
                auto& name = i->get_name();
                auto iid = name_to_id(name);
                remove_connection(iid, true);
            }
            m_incidents.erase(comp);
        }
        m_comps.remove_if([=](auto comp_ptr) {
            return comp_ptr.get() == comp;
        });
        m_comps_by_id.erase(id);
    }

protected:
    inline Comp* get_component(elem_id_t id)
    {
        return m_comps_by_id[id];
    }
    inline Conn* get_connection(elem_id_t id)
    {
        return m_conns_by_id[id];
    }
    inline bool process_exists(elem_id_t id)
    {
        return m_procs.contains(id);
    }
    inline const std::unique_ptr<Process>& get_process(elem_id_t id)
    {
        return m_procs[id];
    }
    // called when an element is to be removed but before any actual removal has occured
    inline virtual void on_removing_element(
        const std::string& name,
        const elem_id_t& id,
        std::optional<const std::exception*>)
    {
        (void)name;
        (void)id;
    }
    inline void remove_element(const elem_id_t& id)
    {
        if (!exists(id))
            return;
        std::string name = get_name_of(id);
        on_removing_element(name, id);
        if (m_procs.contains(id))
            m_procs.erase(id);

        if (is_component(id)) {
            remove_component(id);
        } else {
            remove_connection(id);
        }
        m_named_elements.erase(name);
    }

public:
    inline void remove_element(const std::string& name)
    {
        if (!exists(name))
            return;
        auto id = name_to_id(name);
        on_removing_element(name, id, std::nullopt);
        if (m_procs.contains(id))
            m_procs.erase(id);

        if (is_component(id))
            remove_component(id);
        else
            remove_connection(id);
        m_named_elements.erase(name);
    }
    inline void clear()
    {
        constexpr auto apply_clear = []<typename... Elements>(Elements&... elem) static {
            (elem.clear(), ...);
        };
        apply_clear(
            m_procs,
            m_named_elements,
            m_comps,
            m_comps_by_id,
            m_conns,
            m_conns_by_id,
            m_paused,
            m_initial_resume,
            m_incidents);
    }

private:
    inline void do_recv(elem_id_t pid, std::unique_ptr<Process>& proc)
    {
        if (!proc->awaiting_msg)
            return;
        if (proc->msgq.empty())
            return;
        auto ms = std::move(proc->msgq.front());
        proc->msgq.pop_front();
        if (!exists(ms.sender))
            return;
        const auto sender_id = ms.sender;
        // cannot send from comp to comp
        if (is_component(pid) && is_component(sender_id)) {
            ms.sender_callback(
                std::runtime_error("attempted to message another component directly"));
            return;
        }
        if (is_connector(pid) && is_connector(sender_id)) {
            ms.sender_callback(
                std::runtime_error("attempted to message another connector directly"));
            return;
        }
        Connection* conn { };
        Component* comp { };
        if (is_connector(pid)) {
            conn = m_conns_by_id[pid];
            comp = m_comps_by_id[sender_id];
        } else {
            conn = m_conns_by_id[sender_id];
            comp = m_comps_by_id[pid];
        }
        if (!conn && !comp)
            return;
        if (conn->get_end() != comp && conn->get_start() != comp) {
            ms.sender_callback(
                std::runtime_error("reciever is not connected to this element"));
            return;
        }
        auto call = std::move(*proc->awaiting_msg);
        proc->awaiting_msg = std::nullopt;
        call(*get_name_of(ms.sender), std::move(ms.payload));
        ms.sender_callback(std::nullopt);
    }

protected:
    inline std::optional<const std::string&> get_name_of(elem_id_t id)
    {
        if (is_connector(id)) {
            return m_conns_by_id[id]->get_name();
        } else if (is_component(id)) {
            return m_comps_by_id[id]->get_name();
        } else {
            return std::nullopt;
        }
    }

public:
    inline bool exists(const std::string& n) const
    {
        return m_named_elements.contains(n);
    }

protected:
    inline bool exists(const elem_id_t& n) const
    {
        return is_component(n) || is_connector(n);
    }

public:
    inline bool is_connector(const std::string& n) const
    {
        return exists(n) && m_conns_by_id.contains(m_named_elements.at(n));
    }
    inline bool is_component(const std::string& n) const
    {
        return exists(n) && m_comps_by_id.contains(m_named_elements.at(n));
    }

protected:
    inline bool is_connector(const elem_id_t& n) const
    {
        return m_conns_by_id.contains(n);
    }
    inline bool is_component(const elem_id_t& n) const
    {
        return m_comps_by_id.contains(n);
    }
    template <typename T>
    inline auto get_element_as(const elem_id_t& id) -> T*
    {
        if (is_component(id)) {
            if constexpr (std::derived_from<Comp, T>) {
                return static_cast<T*>(m_comps_by_id[id]);
            } else {
                return dynamic_cast<T*>(m_comps_by_id[id]);
            }
        } else {
            if constexpr (std::derived_from<Conn, T>) {
                return static_cast<T*>(m_conns_by_id[id]);
            } else {
                return dynamic_cast<T*>(m_conns_by_id[id]);
            }
        }
    }

public:
    using ahandle_t = machine::actor::Actor<void>::handle_t;

    inline void poll_all()
    {
        for (auto& [pid, proc] : m_procs) {
            do_recv(pid, proc);
            if (proc->paused) {
                auto call = std::move(*proc->paused);
                proc->paused = std::nullopt;
                call();
            }
        }
        if (!m_initial_resume.empty()) {
            for (const auto& id : m_initial_resume) {
                MachineContext mctx = MachineContext(id, this);
                auto& proc = m_procs[id];
                proc->actor = std::move(proc->pollable->poll(mctx));
            }
            m_initial_resume.clear();
        }
    }
    using incident_t = std::vector<Conn*>;
    inline std::optional<incident_t*>
    get_incident_to(const elem_id_t& id)
    {
        if (!is_component(id)) {
            return std::nullopt;
        }
        Comp* ptr = this->m_comps_by_id[id];
        if (!this->m_incidents.contains(ptr)) {
            return std::nullopt;
        }
        const auto in = &this->m_incidents.at(ptr);
        return std::make_optional(in);
    }
    inline std::optional<incident_t*>
    get_incident_to(const std::string& name)
    {
        if (!is_component(name))
            return std::nullopt;
        return get_incident_to(m_named_elements[name]);
    }
    using adjecent_t = std::vector<Comp*>;
    inline std::optional<adjecent_t>
    get_adjecent_to(const std::string& name)
    {
        const auto incident = get_incident_to(name);
        if (!incident.has_value())
            return std::nullopt;
        const auto n = m_comps_by_id.at(name);
        std::vector<const Component*> ret { };
        for (const auto i : **incident) {
            if (i->get_end() != n) {
                ret.push_back(i->get_end());
            } else {
                ret.push_back(i->get_start());
            }
        }
        return std::make_optional(ret);
    }

    using comp_ref = const std::list<std::shared_ptr<Comp>>&;
    using conn_ref = const std::list<std::shared_ptr<Conn>>&;

    inline comp_ref get_components() const
    {
        return this->m_comps;
    }
    inline conn_ref get_connections() const
    {
        return this->m_conns;
    }
    inline auto get_components_begin() -> auto
    {
        return this->m_comps.begin();
    }
    inline auto get_components_end() -> auto
    {
        return this->m_comps.end();
    }
    inline auto get_connections_begin() -> auto
    {
        return this->m_conns.begin();
    }
    inline auto get_connections_end() -> auto
    {
        return this->m_conns.end();
    }
    inline std::optional<elem_id_t> query_component_id(const std::string& sv)
    {
        return exists(sv)
            ? name_to_id(sv)
            : std::nullopt;
    }
    using comp_or_conn_ptr_t = std::variant<Comp*, Conn*>;
    inline std::optional<Comp*> query_component(const std::string& sv)
    {
        if (is_component(sv)) {
            return m_comps_by_id[name_to_id(sv)];
        }
        return std::nullopt;
    }
    inline std::optional<const Comp*> query_component(const std::string& sv) const
    {
        if (is_component(sv)) {
            return m_comps_by_id.at(name_to_id(sv));
        }
        return std::nullopt;
    }
    inline std::optional<Conn*> query_connection(const std::string& sv)
    {
        if (is_connector(sv)) {
            return m_conns_by_id[name_to_id(sv)];
        }
        return std::nullopt;
    }
    inline std::optional<const Conn*> query_connection(const std::string& sv) const
    {
        if (is_connector(sv)) {
            return m_conns_by_id.at(name_to_id(sv));
        }
        return std::nullopt;
    }
    inline std::optional<MachineGraph::comp_or_conn_ptr_t>
    query_element(const std::string& sv)
    {
        if (auto comp = query_component(sv); comp) {
            return MachineGraph::comp_or_conn_ptr_t { *comp };
        } else if (auto conn = query_connection(sv); conn) {
            return MachineGraph::comp_or_conn_ptr_t { *conn };
        }
        return std::nullopt;
    }

    inline auto get_elements() -> auto
    {
        using namespace std::views;
        const auto t = [](auto& c) {
            return comp_or_conn_ptr_t { c.get() };
        };
        return concat(transform(m_comps, t), transform(m_conns, t));
    }
    template <typename T>
    inline auto get_elements_as() -> auto
    {
        static_assert(std::derived_from<Comp, T> && std::derived_from<Conn, T>);
        using namespace std::views;
        const auto t = [](auto& c) {
            return static_cast<T*>(c.get());
        };
        return concat(transform(m_comps, t), transform(m_conns, t));
    }

    // As Scheduler
public:
    inline virtual void pause(const std::uint32_t& id, shed::pause_callback_t clb)
    {
        // m_paused.push_back(std::make_pair(name, std::move(clb)));
        m_procs[id]->paused = std::move(clb);
    }
    inline virtual void send(
        const std::uint32_t& sender,
        std::string recipent,
        message_t msg,
        shed::send_callback_t c)
    {
        if (exists(recipent) || !exists(sender)) {
            auto& proc = m_procs[name_to_id(recipent)];
            proc->msgq.emplace_back(
                sender,
                std::move(msg),
                std::move(c));
        }
    }
    inline virtual void recv(
        const std::uint32_t& self,
        shed::recv_callback_t c)
    {
        m_procs[self]->awaiting_msg = c;
    }
    inline virtual std::optional<std::pair<std::string, message_t>> try_recv(
        const std::uint32_t& self)
    {
        auto& proc = m_procs[self];
        if (proc->msgq.empty())
            return { };
        std::optional<std::pair<std::string, message_t>> msg;
        const auto capture_msg = [&](std::string s, message_t&& m) {
            msg = { s, std::move(m) };
        };
        proc->awaiting_msg = capture_msg;
        do_recv(self, proc);
        proc->awaiting_msg = std::nullopt;
        return msg;
    }
    inline virtual void broadcast(
        const std::uint32_t& self,
        message_t&& msg,
        shed::broadcast_callback_t clb,
        std::optional<const std::vector<std::string>&> recipents)
    {
        std::optional<
            std::vector<shed::broadcast_fail_t>>
            fails;
        const auto deliver_to = [&](const std::string& proc_name) {
            if (exists(proc_name)) {
                auto proc_id = name_to_id(proc_name);
                auto& proc = m_procs.at(proc_id);
                auto cpy_msg = message_t(msg);
                proc->msgq.emplace_back(
                    self,
                    std::move(cpy_msg),
                    [](auto) { });
            } else if (!fails) {
                fails = std::vector<shed::broadcast_fail_t>();
                fails->push_back(
                    std::make_pair(
                        proc_name,
                        std::runtime_error("recipent does not exist")));
            } else {
                fails->push_back(
                    std::make_pair(
                        proc_name,
                        std::runtime_error("recipent does not exist")));
            }
        };
        if (recipents && !recipents->empty()) {
            for (const auto& proc_name : *recipents) {
                deliver_to(proc_name);
            }
        } else if (auto inc = get_incident_to(self); inc && !(*inc)->empty()) {
            using namespace std::views;
            for (const auto& proc_name : **inc | transform([&](const auto* inc) {
                     return inc->get_name();
                 })) {
                deliver_to(proc_name);
            }
        }
        clb(std::move(fails));
    }
};
}
