#include "Region/Ports/PlanarTargetPort.h"

#include <limits>

PlanarTargetPort::PlanarTargetPort()
{
    setName("Planar");
}

PlanarTargetPort::~PlanarTargetPort() {}

std::string PlanarTargetPort::getClassName() const
{
    return "PlanarTargetPort";
}

std::string PlanarTargetPort::getType() const
{
    return "Planar";
}

size_t PlanarTargetPort::getDimensionCount() const
{
    return 0;
}

CADacomb::SceneGraph::PortGender PlanarTargetPort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t PlanarTargetPort::getMaxAttachments() const
{
    return 0;
}

size_t PlanarTargetPort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

glm::dmat4 PlanarTargetPort::portToMatrix(const std::vector<double>&) const
{
    return glm::dmat4(1.0);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/Roadblock.h"
#include "Region/Ports/PlanarSourcePort.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("PlanarPorts/CompatibilityAndProperties")
{
    PlanarSourcePort source;
    PlanarTargetPort target;

    CHECK(source.getClassName() == "PlanarSourcePort");
    CHECK(source.getType() == "Planar");
    CHECK(source.getGender() == CADacomb::SceneGraph::PortGender::Male);
    CHECK(source.getMaxAttachments() == 0);
    CHECK(source.getMaxLinks() == std::numeric_limits<size_t>::max());
    CHECK(dynamic_cast<const CADacomb::SceneGraph::Roadblock*>(&source) == nullptr);
    CHECK(dynamic_cast<const ContentHost*>(&source) == nullptr);

    CHECK(target.getClassName() == "PlanarTargetPort");
    CHECK(target.getType() == "Planar");
    CHECK(target.getGender() == CADacomb::SceneGraph::PortGender::Female);
    CHECK(target.getMaxAttachments() == 0);
    CHECK(target.getMaxLinks() == std::numeric_limits<size_t>::max());
    CHECK(dynamic_cast<const CADacomb::SceneGraph::Roadblock*>(&target) == nullptr);
    CHECK(dynamic_cast<const ContentHost*>(&target) != nullptr);
    CHECK(target.isContentHost());

    CHECK(source.isCompatibleWith(target));
    CHECK(target.isCompatibleWith(source));
}
#endif
