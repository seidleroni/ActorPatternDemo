#ifndef ACTUATOR_H
#define ACTUATOR_H

#include "framework/ActiveObject.h"
#include "messages/messages.h"

class Actuator : public ActiveObject<Actuator, 8, HeaterCommand>
{
public:
    using ActiveObject::ActiveObject;

    void on_receive(const HeaterCommand& msg);
    void on_receive_unknown(const etl::imessage& msg);
};

#endif // ACTUATOR_H
