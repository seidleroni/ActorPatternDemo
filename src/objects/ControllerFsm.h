#ifndef CONTROLLER_FSM_H
#define CONTROLLER_FSM_H

#include "etl/hfsm.h"
#include "framework/FsmState.h"
#include "framework/MessageBus.h"
#include "messages/messages.h"

// State IDs — sequential, zero-based (required by ETL).
enum class CtrlStateId : etl::fsm_state_id_t
{
    Idle = 0,
    Active,   // composite parent
    Heating,  // child of Active
    Steady,   // child of Active
    Cooling,  // child of Active
    Fault,
    COUNT
};

// Forward-declare the FSM context so states can reference it as TContext.
class ControllerFsm;

// ---------------------------------------------------------------------------
// States — defined before ControllerFsm so they can be held by value.
// (etl::fsm_state only needs TContext to be declared, not complete.)
// ---------------------------------------------------------------------------

class CtrlIdle : public FsmState<ControllerFsm, CtrlIdle, CtrlStateId::Idle, SetPoint>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const SetPoint& msg);
};

class CtrlActive : public FsmState<ControllerFsm, CtrlActive, CtrlStateId::Active, SensorFault>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const SensorFault& msg);
};

class CtrlHeating : public FsmState<ControllerFsm, CtrlHeating, CtrlStateId::Heating, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlSteady : public FsmState<ControllerFsm, CtrlSteady, CtrlStateId::Steady, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlCooling : public FsmState<ControllerFsm, CtrlCooling, CtrlStateId::Cooling, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlFault : public FsmState<ControllerFsm, CtrlFault, CtrlStateId::Fault, SetPoint>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const SetPoint& msg);
};

// ---------------------------------------------------------------------------
// FSM context — shared data accessible from every state via context().
// ---------------------------------------------------------------------------
class ControllerFsm : public etl::hfsm
{
public:
    static constexpr etl::message_router_id_t FSM_ROUTER_ID = 254;
    static constexpr float DEADBAND = 0.3f;

    float setpoint_C = 0.0f;
    float current_C  = 0.0f;
    bool  heater_on  = false;

    MessageBus<5>* bus = nullptr;  // set by Controller before start

    ControllerFsm();

    void publishHeater(bool on);
    void publishStatus();

private:
    CtrlIdle    idle_;
    CtrlActive  active_;
    CtrlHeating heating_;
    CtrlSteady  steady_;
    CtrlCooling cooling_;
    CtrlFault   fault_;

    etl::ifsm_state* stateList_[static_cast<size_t>(CtrlStateId::COUNT)];
};

#endif // CONTROLLER_FSM_H
