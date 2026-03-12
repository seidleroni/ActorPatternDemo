#include "ControllerFsm.h"
#include "bsp/bsp.h"

// ---------------------------------------------------------------------------
// ControllerFsm
// ---------------------------------------------------------------------------

ControllerFsm::ControllerFsm()
    : etl::hfsm(FSM_ROUTER_ID)
{
    // Build state list (must match sequential CtrlStateId order).
    stateList_[0] = &idle_;
    stateList_[1] = &active_;
    stateList_[2] = &heating_;
    stateList_[3] = &steady_;
    stateList_[4] = &cooling_;
    stateList_[5] = &fault_;

    set_states(stateList_, static_cast<size_t>(CtrlStateId::COUNT));

    // Establish hierarchy: Active is parent of Heating, Steady, Cooling.
    // First child added becomes the default child (entered when Active is entered).
    active_.add_child_state(heating_);
    active_.add_child_state(steady_);
    active_.add_child_state(cooling_);
}

void ControllerFsm::publishHeater(bool on)
{
    heater_on = on;
    if (bus)
        bus->publish(HeaterCommand(on));
}

void ControllerFsm::publishStatus()
{
    if (bus)
        bus->publish(StatusUpdate(current_C, setpoint_C, heater_on));
}

// ---------------------------------------------------------------------------
// Idle
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlIdle::on_enter_state()
{
    bsp::printf("[Controller] -> Idle\n");
    return No_State_Change;
}

etl::fsm_state_id_t CtrlIdle::on_event(const SetPoint& msg)
{
    context().setpoint_C = msg.target_C;
    bsp::printf("[Controller] SetPoint %.1f C -> Active\n", msg.target_C);
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::Active);
}

// ---------------------------------------------------------------------------
// Active (composite parent)
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlActive::on_enter_state()
{
    bsp::printf("[Controller] -> Active\n");
    return No_State_Change;
}

etl::fsm_state_id_t CtrlActive::on_event(const SensorFault&)
{
    bsp::printf("[Controller] SensorFault! -> Fault\n");
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::Fault);
}

// ---------------------------------------------------------------------------
// Heating (child of Active)
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlHeating::on_enter_state()
{
    bsp::printf("[Controller] -> Heating\n");
    context().publishHeater(true);
    return No_State_Change;
}

void CtrlHeating::on_exit_state()
{
    bsp::printf("[Controller] Heating ->\n");
}

etl::fsm_state_id_t CtrlHeating::on_event(const TemperatureReading& msg)
{
    auto& ctx = context();
    ctx.current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C >= ctx.setpoint_C)
    {
        bsp::printf("[Controller] %.1f C >= setpoint -> Steady\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::Steady);
    }

    return next;
}

// ---------------------------------------------------------------------------
// Steady (child of Active)
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlSteady::on_enter_state()
{
    bsp::printf("[Controller] -> Steady\n");
    context().publishHeater(false);
    return No_State_Change;
}

etl::fsm_state_id_t CtrlSteady::on_event(const TemperatureReading& msg)
{
    auto& ctx = context();
    ctx.current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C < ctx.setpoint_C - ControllerFsm::DEADBAND)
    {
        bsp::printf("[Controller] %.1f C < setpoint-deadband -> Heating\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::Heating);
    }
    else if (msg.temperature_C > ctx.setpoint_C + ControllerFsm::DEADBAND)
    {
        bsp::printf("[Controller] %.1f C > setpoint+deadband -> Cooling\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::Cooling);
    }

    return next;
}

// ---------------------------------------------------------------------------
// Cooling (child of Active)
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlCooling::on_enter_state()
{
    bsp::printf("[Controller] -> Cooling\n");
    context().publishHeater(false);
    return No_State_Change;
}

void CtrlCooling::on_exit_state()
{
    bsp::printf("[Controller] Cooling ->\n");
}

etl::fsm_state_id_t CtrlCooling::on_event(const TemperatureReading& msg)
{
    auto& ctx = context();
    ctx.current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C <= ctx.setpoint_C)
    {
        bsp::printf("[Controller] %.1f C <= setpoint -> Steady\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::Steady);
    }

    return next;
}

// ---------------------------------------------------------------------------
// Fault
// ---------------------------------------------------------------------------

etl::fsm_state_id_t CtrlFault::on_enter_state()
{
    bsp::printf("[Controller] -> Fault (heater OFF)\n");
    context().publishHeater(false);
    return No_State_Change;
}

etl::fsm_state_id_t CtrlFault::on_event(const SetPoint& msg)
{
    bsp::printf("[Controller] SetPoint %.1f C in Fault -> Idle (reset)\n", msg.target_C);
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::Idle);
}
