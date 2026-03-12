#pragma once

#include "etl/hfsm.h"
#include "framework/FsmState.h"
#include "framework/MessageBus.h"
#include "messages/messages.h"

// State IDs — sequential, zero-based (required by ETL).
enum class CtrlStateId : etl::fsm_state_id_t
{
    IDLE = 0,
    ACTIVE,   // composite parent
    HEATING,  // child of Active
    STEADY,   // child of Active
    COOLING,  // child of Active
    FAULT,
    COUNT
};

// Forward-declare the FSM context so states can reference it as TContext.
class ControllerFsm;

// ---------------------------------------------------------------------------
// States — defined before ControllerFsm so they can be held by value.
// (etl::fsm_state only needs TContext to be declared, not complete.)
// ---------------------------------------------------------------------------

class CtrlIdle : public FsmState<ControllerFsm, CtrlIdle, CtrlStateId::IDLE, SetPoint>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const SetPoint& msg);
};

class CtrlActive : public FsmState<ControllerFsm, CtrlActive, CtrlStateId::ACTIVE, SensorFault>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const SensorFault& msg);
};

class CtrlHeating : public FsmState<ControllerFsm, CtrlHeating, CtrlStateId::HEATING, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlSteady : public FsmState<ControllerFsm, CtrlSteady, CtrlStateId::STEADY, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlCooling : public FsmState<ControllerFsm, CtrlCooling, CtrlStateId::COOLING, TemperatureReading>
{
public:
    etl::fsm_state_id_t on_enter_state();
    void on_exit_state();
    etl::fsm_state_id_t on_event(const TemperatureReading& msg);
};

class CtrlFault : public FsmState<ControllerFsm, CtrlFault, CtrlStateId::FAULT, SetPoint>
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

    float m_setpoint_C = 0.0f;
    float m_current_C  = 0.0f;
    bool  m_heaterOn   = false;

    IMessageBus* m_bus = nullptr;  // set by Controller before start

    ControllerFsm();

    void publishHeater(bool on);
    void publishStatus();

private:
    CtrlIdle    m_idle;
    CtrlActive  m_active;
    CtrlHeating m_heating;
    CtrlSteady  m_steady;
    CtrlCooling m_cooling;
    CtrlFault   m_fault;

    etl::ifsm_state* m_stateList[static_cast<size_t>(CtrlStateId::COUNT)];
};
