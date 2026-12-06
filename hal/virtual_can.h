#ifndef VIRTUAL_CAN_H
#define VIRTUAL_CAN_H

#include "can_hal.h"

class VirtualCAN : public CANHAL
{
private:
    int socketFd = -1;

public:
    VirtualCAN() = default;

    VirtualCAN(const VirtualCAN&) = delete;
    VirtualCAN& operator=(const VirtualCAN&) = delete;

    ~VirtualCAN() override;

    bool open(const char* interfaceName) override;

    bool send(
        const CANMessages::Frame& frame) override;

    bool receive(
        CANMessages::Frame& frame) override;

    void close() override;
};

#endif