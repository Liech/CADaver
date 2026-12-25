#include "Geometry/Curve/CurveSourcePort.h"

#include <limits>

CurveSourcePort::CurveSourcePort()
{
    setName("CurveOutput");
}

CurveSourcePort::~CurveSourcePort() {}

std::string CurveSourcePort::getClassName() const
{
    return "CurveSourcePort";
}

std::string CurveSourcePort::getType() const
{
    return "Curve";
}

size_t CurveSourcePort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender CurveSourcePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t CurveSourcePort::getMaxAttachments() const
{
    return 0;
}

size_t CurveSourcePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool CurveSourcePort::isRoadblock() const
{
    return false;
}

glm::dmat4 CurveSourcePort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
