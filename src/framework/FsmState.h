#ifndef FSM_STATE_H
#define FSM_STATE_H

#include "etl/fsm.h"

// Thin wrapper over etl::fsm_state that eliminates two pieces of boilerplate:
//   1. Automatic cast from enum to fsm_state_id_t (use your own enum class)
//   2. Default on_event_unknown() returns No_State_Change (override only when needed)
//
// Template parameters:
//   TContext   — the FSM type (etl::fsm, etl::hfsm, or a subclass)
//   TDerived  — the concrete state class (CRTP)
//   STATE_ID  — state ID, can be an enum class value (auto-cast to fsm_state_id_t)
//   TMessages — message types this state handles

template <typename TContext, typename TDerived, auto STATE_ID, typename... TMessages>
class FsmState : public etl::fsm_state<TContext, TDerived,
                                        static_cast<etl::fsm_state_id_t>(STATE_ID),
                                        TMessages...>
{
public:
    TContext& context() { return this->get_fsm_context(); }
    const TContext& context() const { return this->get_fsm_context(); }

    etl::fsm_state_id_t on_event_unknown(const etl::imessage&)
    {
        return etl::ifsm_state::No_State_Change;
    }
};

#endif // FSM_STATE_H
