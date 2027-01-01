- sync for internal pollable derived synchronization
- add missing builders: LogicGate, OneWay, LogicCable, Switch
- add logic gates that treat integer messages as either ON (non-zero) and OFF (zero)
- expand CPU instruction set and maybe rework the way its implemented (dynamic casts)
  make instructions a std::variant, that gets matched in special functions like to_string()
  or execute()
- fix a bug with CPU changing size
- some sort of testing framework?
- class AgentGraph type? an Agent would be a user controlled (via lisp) element of the graph
 that is not seen by other components and scheduled differently from them. It could interact
 with other elements via some sort of "dynamic dispatch". There would be a common interface
 for all graph elements that accepts a "method" call on the component.
 The agent (i hate this name it has to be changed) could "call" methods on other element
 for example:
```lisp
; !! would be an implicit method call on the element that is under the cursor
(!! set!-pc 0)
; this would call a method "set!-cp" with argument 0 on the current element
; if that element is a CPU component then this call would be handled
```
 dynamic method calls:
```cpp
response_t CPU::handle_dyn_call(const std::string_view method,
                                std::vector<std::any>& args)
{
    if(method.compare("set!-pc") == 0
        && args.size() == 1
        && args[0].typeid() == typeid(int)){
        return this->handle_dyn_set_pc(std::any_cast<int>(args[0]));
    }
}
```
  The agent would be a special actor that yields on certain instructions,
  and this yielding would somehow need to start in LISP.
```lisp
; such a call would need to pause the execution of the lisp code somehow
; and then yield the agent actor. I guess an internal (yield) procedure
; could (through call/cc) "finish" the execution prematurely with the scheme state intact
; and then on a subsequent poll a special call like (resume) would use the continuation to
; resume the "asynchronous" LISP code. The question of properly passing function return
; values into the LISP state remains but I think it could be done by just manually
; setting a special (*result*) variable that contains the list of returned values.
; This essentially works like a system call, (!! ...) sets some special flag in the object
; via a normall extern C function, it then yields (prematurely returns) the LISP code
; via call/cc and sets the continuation. The agent actor now sets up everything that would
; need to be set up, and yields. When everything that was needed to serve the call is in place
; the agent sets (*result*) and calls (resume), the LISP system call then returns that result
; and LISP code goes on. Maybe (*result*) could be a special function, that passes execution
; into the actor and at the same time undefs *result*, so that it remains hidden from the
; userspace agent LISP.
(!! set!-pc 0)
```
- text editor, borrowed from bootleg, with internal patch table (or whatever the name is)
 so that UNDO is possible
 - change all drawing code to be dependent upon style
- immediate mode drawing of components:
```cpp
draw::BeginBody(m_bounds);
// various draw calls
draw::EndBody();
```
