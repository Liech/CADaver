#include "Database/Port/Joint/SingleMatrixPort.h"

SingleMatrixPort::SingleMatrixPort()
{
    setName("Child");
}

SingleMatrixPort::~SingleMatrixPort() {}

std::string SingleMatrixPort::getClassName() const
{
    return "SingleMatrixPort";
}

size_t SingleMatrixPort::getMaxAttachments() const
{
    return 1;
}

size_t SingleMatrixPort::getMaxLinks() const
{
    return 1;
}
