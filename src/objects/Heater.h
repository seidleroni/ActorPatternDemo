#ifndef HEATER_H
#define HEATER_H

#include "etl/fsm.h"
#include "framework/ActiveObject.h"
#include "framework/FsmState.h"
#include "messages/messages.h"

// State IDs for the flat Heater FSM.
enum class HeaterStateId : etl::fsm_state_id_t
{
    Off = 0,
    On,
    COUNT
};

// Forward-declare so states can reference it as TContext.
class HeaterFsm;

// ---------------------------------------------------------------------------
// States — defined before HeaterFsm so they can be held by value.
// ---------------------------------------------------------------------------

class HtrOff : public FsmState<HeaterFsm, HtrOff, HeaterStateId::Off, HeaterCommand>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const HeaterCommand& msg);
};

class HtrOn : public FsmState<HeaterFsm, HtrOn, HeaterStateId::On, HeaterCommand>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const HeaterCommand& msg);
};

// ---------------------------------------------------------------------------
// HeaterFsm — flat FSM context
// ---------------------------------------------------------------------------
class HeaterFsm : public etl::fsm
{
public:
    static constexpr etl::message_router_id_t FSM_ROUTER_ID = 253;

    HeaterFsm();

private:
    HtrOff m_off;
    HtrOn  m_on;

    etl::ifsm_state* m_stateList[static_cast<size_t>(HeaterStateId::COUNT)];
};

// ---------------------------------------------------------------------------
// Heater ActiveObject — owns the HeaterFsm and forwards messages to it
// ---------------------------------------------------------------------------
class Heater : public ActiveObject<Heater, 8, HeaterCommand>
{
public:
    explicit Heater(etl::message_router_id_t id);

    void on_receive(const HeaterCommand& msg);
    void on_receive_unknown(const etl::imessage& msg);

private:
    HeaterFsm m_fsm;
};

#endif // HEATER_H
