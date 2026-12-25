#include "Physics/Joint/SingleBasePort.h"

SingleBasePort::SingleBasePort()
{
    setName("Child");
}

SingleBasePort::~SingleBasePort() {}

std::string SingleBasePort::getClassName() const
{
    return "SingleBasePort";
}

size_t SingleBasePort::getMaxAttachments() const
{
    return 1;
}

size_t SingleBasePort::getMaxLinks() const
{
    return 1;
}

size_t SingleBasePort::getMaxConnections() const
{
    return 1;
}
