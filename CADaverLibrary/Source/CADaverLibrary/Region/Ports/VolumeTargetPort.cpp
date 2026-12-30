#include "Region/Ports/VolumeTargetPort.h"

#include <limits>

VolumeTargetPort::VolumeTargetPort()
{
    setName("Volume");
}

VolumeTargetPort::~VolumeTargetPort() {}

std::string VolumeTargetPort::getClassName() const
{
    return "VolumeTargetPort";
}

std::string VolumeTargetPort::getType() const
{
    return "Volume";
}

size_t VolumeTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender VolumeTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t VolumeTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t VolumeTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool VolumeTargetPort::isRoadblock() const
{
    return false;
}

glm::dmat4 VolumeTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

#ifdef ISTESTPROJECT
#include "Region/Ports/VolumeSourcePort.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("VolumePorts/CompatibilityAndProperties")
{
    VolumeSourcePort source;
    VolumeTargetPort target;

    CHECK(source.getClassName() == "VolumeSourcePort");
    CHECK(source.getType() == "Volume");
    CHECK(source.getGender() == CADacomb::SceneGraph::PortGender::Male);
    CHECK(source.getMaxAttachments() == 0);
    CHECK(source.getMaxLinks() == std::numeric_limits<size_t>::max());
    CHECK_FALSE(source.isRoadblock());

    CHECK(target.getClassName() == "VolumeTargetPort");
    CHECK(target.getType() == "Volume");
    CHECK(target.getGender() == CADacomb::SceneGraph::PortGender::Female);
    CHECK(target.getMaxAttachments() == 0);
    CHECK(target.getMaxLinks() == std::numeric_limits<size_t>::max());
    CHECK_FALSE(target.isRoadblock());

    CHECK(source.isCompatibleWith(target));
    CHECK(target.isCompatibleWith(source));
}
#endif
