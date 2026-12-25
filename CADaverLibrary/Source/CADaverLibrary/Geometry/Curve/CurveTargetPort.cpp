#include "Geometry/Curve/CurveTargetPort.h"

CurveTargetPort::CurveTargetPort()
{
    setName("CurveInput");
}

CurveTargetPort::~CurveTargetPort() {}

std::string CurveTargetPort::getClassName() const
{
    return "CurveTargetPort";
}

std::string CurveTargetPort::getType() const
{
    return "Curve";
}

size_t CurveTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender CurveTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Male;
}

size_t CurveTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t CurveTargetPort::getMaxLinks() const
{
    return 1;
}

bool CurveTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 CurveTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}
