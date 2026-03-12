#include "Heater.h"
#include "bsp/bsp.h"

// ---------------------------------------------------------------------------
// HeaterFsm
// ---------------------------------------------------------------------------

HeaterFsm::HeaterFsm()
    : etl::fsm(FSM_ROUTER_ID)
{
    m_stateList[0] = &m_off;
    m_stateList[1] = &m_on;

    set_states(m_stateList, static_cast<size_t>(HeaterStateId::COUNT));
}

// ---------------------------------------------------------------------------
// HtrOff
// ---------------------------------------------------------------------------

etl::fsm_state_id_t HtrOff::on_enter_state()
{
    bsp::printf("[Heater]     -> Off\n");
    return No_State_Change;
}

void HtrOff::on_exit_state()
{
    bsp::printf("[Heater]     Off ->\n");
}

etl::fsm_state_id_t HtrOff::on_event(const HeaterCommand& msg)
{
    etl::fsm_state_id_t next = No_State_Change;
    if (msg.enable)
    {
        next = static_cast<etl::fsm_state_id_t>(HeaterStateId::ON);
    }
    return next;
}

// ---------------------------------------------------------------------------
// HtrOn
// ---------------------------------------------------------------------------

etl::fsm_state_id_t HtrOn::on_enter_state()
{
    bsp::printf("[Heater]     -> On\n");
    return No_State_Change;
}

void HtrOn::on_exit_state()
{
    bsp::printf("[Heater]     On ->\n");
}

etl::fsm_state_id_t HtrOn::on_event(const HeaterCommand& msg)
{
    etl::fsm_state_id_t next = No_State_Change;
    if (!msg.enable)
    {
        next = static_cast<etl::fsm_state_id_t>(HeaterStateId::OFF);
    }
    return next;
}

// ---------------------------------------------------------------------------
// Heater ActiveObject
// ---------------------------------------------------------------------------

Heater::Heater(etl::message_router_id_t id)
    : ActiveObject(id)
{
    m_fsm.start();
}

void Heater::on_receive(const HeaterCommand& msg)
{
    m_fsm.receive(msg);
}

void Heater::on_receive_unknown(const etl::imessage& msg)
{
    bsp::printf("[Heater]     Unknown message id: %d\n", int(msg.get_message_id()));
}
