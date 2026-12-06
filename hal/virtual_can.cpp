#include "virtual_can.h"

#include <linux/can.h>
#include <linux/can/raw.h>

#include <sys/socket.h>
#include <net/if.h>
#include <unistd.h>
#include <cstring>

VirtualCAN::~VirtualCAN()
{
    close();
}

bool VirtualCAN::open(const char* interfaceName)
{
    close();

    socketFd = ::socket(
        PF_CAN,
        SOCK_RAW | SOCK_NONBLOCK,
        CAN_RAW);

    if (socketFd < 0)
    {
        return false;
    }

    unsigned int interfaceIndex =
        if_nametoindex(interfaceName);

    if (interfaceIndex == 0)
    {
        close();
        return false;
    }

    sockaddr_can address{};

    address.can_family = AF_CAN;
    address.can_ifindex = interfaceIndex;

    if (::bind(
            socketFd,
            reinterpret_cast<sockaddr*>(&address),
            sizeof(address)) < 0)
    {
        close();
        return false;
    }

    return true;
}

bool VirtualCAN::send(
    const CANMessages::Frame& frame)
{
    if (socketFd < 0 ||
        frame.dlc > 8 ||
        frame.id > CAN_SFF_MASK)
    {
        return false;
    }

    can_frame nativeFrame{};

    nativeFrame.can_id = frame.id;
    nativeFrame.can_dlc = frame.dlc;

    std::memcpy(
        nativeFrame.data,
        frame.data,
        frame.dlc);

    return ::write(
        socketFd,
        &nativeFrame,
        sizeof(nativeFrame))
        == sizeof(nativeFrame);
}

bool VirtualCAN::receive(
    CANMessages::Frame& frame)
{
    if (socketFd < 0)
    {
        return false;
    }

    can_frame nativeFrame{};

    ssize_t bytes = ::read(
        socketFd,
        &nativeFrame,
        sizeof(nativeFrame));

    if (bytes != sizeof(nativeFrame))
    {
        return false;
    }

    if (nativeFrame.can_id &
        (CAN_EFF_FLAG | CAN_RTR_FLAG | CAN_ERR_FLAG))
    {
        return false;
    }

    if (nativeFrame.can_dlc > 8)
    {
        return false;
    }

    frame = CANMessages::Frame{};

    frame.id = nativeFrame.can_id & CAN_SFF_MASK;
    frame.dlc = nativeFrame.can_dlc;

    std::memcpy(
        frame.data,
        nativeFrame.data,
        frame.dlc);

    return true;
}

void VirtualCAN::close()
{
    if (socketFd >= 0)
    {
        ::close(socketFd);
        socketFd = -1;
    }
}