#include "Physics/Joint/SingleBasePort.h"

#include <stdexcept>

SingleBasePort::SingleBasePort()
{
    setName("Child");
}

SingleBasePort::~SingleBasePort() {}

std::string SingleBasePort::getClassName() const
{
    return "SingleBasePort";
}

std::string SingleBasePort::getType() const
{
    return "Base";
}

size_t SingleBasePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender SingleBasePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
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

bool SingleBasePort::isRoadblock() const
{
    return false;
}

glm::dmat4 SingleBasePort::portToMatrix(const std::vector<double>& parameters) const
{
    if (!parameters.empty())
    {
        throw std::invalid_argument("SingleBasePort expects 0 parameters");
    }
    return glm::dmat4(1.0);
}
