#ifndef CAN_HAL_H
#define CAN_HAL_H

#include "can_messages.h"

class CANHAL
{
public:
    virtual ~CANHAL() = default;

    virtual bool open(const char* interfaceName) = 0;

    virtual bool send(
        const CANMessages::Frame& frame) = 0;

    virtual bool receive(
        CANMessages::Frame& frame) = 0;

    virtual void close() = 0;
};

#endif