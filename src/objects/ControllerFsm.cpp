#include "ControllerFsm.h"
#include "bsp/bsp.h"

// ---------------------------------------------------------------------------
// ControllerFsm
// ---------------------------------------------------------------------------

ControllerFsm::ControllerFsm()
    : etl::hfsm(FSM_ROUTER_ID)
{
    // Build state list (must match sequential CtrlStateId order).
    m_stateList[0] = &m_idle;
    m_stateList[1] = &m_active;
    m_stateList[2] = &m_heating;
    m_stateList[3] = &m_steady;
    m_stateList[4] = &m_cooling;
    m_stateList[5] = &m_fault;

    set_states(m_stateList, static_cast<size_t>(CtrlStateId::COUNT));

    // Establish hierarchy: Active is parent of Heating, Steady, Cooling.
    // First child added becomes the default child (entered when Active is entered).
    m_active.add_child_state(m_heating);
    m_active.add_child_state(m_steady);
    m_active.add_child_state(m_cooling);
}

void ControllerFsm::publishHeater(bool on)
{
    m_heaterOn = on;
    if (m_bus)
        m_bus->publish(HeaterCommand(on));
}

void ControllerFsm::publishStatus()
{
    if (m_bus)
        m_bus->publish(StatusUpdate(m_current_C, m_setpoint_C, m_heaterOn));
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
    context().m_setpoint_C = msg.target_C;
    bsp::printf("[Controller] SetPoint %.1f C -> Active\n", msg.target_C);
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::ACTIVE);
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
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::FAULT);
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
    ctx.m_current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C >= ctx.m_setpoint_C)
    {
        bsp::printf("[Controller] %.1f C >= setpoint -> Steady\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::STEADY);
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
    ctx.m_current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C < ctx.m_setpoint_C - ControllerFsm::DEADBAND)
    {
        bsp::printf("[Controller] %.1f C < setpoint-deadband -> Heating\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::HEATING);
    }
    else if (msg.temperature_C > ctx.m_setpoint_C + ControllerFsm::DEADBAND)
    {
        bsp::printf("[Controller] %.1f C > setpoint+deadband -> Cooling\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::COOLING);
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
    ctx.m_current_C = msg.temperature_C;
    ctx.publishStatus();

    etl::fsm_state_id_t next = No_State_Change;
    if (msg.temperature_C <= ctx.m_setpoint_C)
    {
        bsp::printf("[Controller] %.1f C <= setpoint -> Steady\n", msg.temperature_C);
        next = static_cast<etl::fsm_state_id_t>(CtrlStateId::STEADY);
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
    return static_cast<etl::fsm_state_id_t>(CtrlStateId::IDLE);
}
