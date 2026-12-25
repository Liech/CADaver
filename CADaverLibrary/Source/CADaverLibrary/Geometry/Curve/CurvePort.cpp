#include "Geometry/Curve/CurvePort.h"

#include <limits>
#include "CADacomb/Geometry/CAD/Interface/Topology/Edge.h"
#include <stdexcept>

CurvePort::CurvePort()
{
    setName("Curve");
}

CurvePort::~CurvePort() {}

std::string CurvePort::getClassName() const
{
    return "CurvePort";
}

std::string CurvePort::getType() const
{
    return "Base";
}

size_t CurvePort::getDimensionCount() const
{
    return 2;
}

CADacomb::SceneGraph::PortGender CurvePort::getGender() const
{
    return CADacomb::SceneGraph::PortGender::Female;
}

size_t CurvePort::getMaxAttachments() const
{
    return std::numeric_limits<size_t>::max();
}

size_t CurvePort::getMaxLinks() const
{
    return std::numeric_limits<size_t>::max();
}

bool CurvePort::isRoadblock() const
{
    return false;
}

std::vector<double> CurvePort::getDefaultParameters() const
{
    return { 0.0, 0.0 };
}

glm::dmat4 CurvePort::portToMatrix(const std::vector<double>& parameters) const
{
    if (parameters.size() != 2)
    {
        throw std::invalid_argument("CurvePort expects 2 parameters");
    }

    return sampler.getTransform(parameters[0], parameters[1]);
}

std::vector<double> CurvePort::matrixToPort(const glm::dmat4& matrix) const
{
    double startProgress = sampler.findClosestProgress(glm::dvec3(matrix[3]));
    return { startProgress, 0.0 };
}

nlohmann::json CurvePort::toJson() const
{
    nlohmann::json json = Port::toJson();
    json["Sampler"]     = sampler.toJson();
    return json;
}

void CurvePort::fromJson(const nlohmann::json& json)
{
    Port::fromJson(json);
    sampler.fromJson(json.at("Sampler"));
}

const CADacomb::CAD::SplineSampler& CurvePort::getSampler() const
{
    return sampler;
}

void CurvePort::setSampler(const CADacomb::CAD::SplineSampler& newSampler)
{
    sampler = newSampler;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CurvePort/PropertiesEvaluateAndJsonRoundTrip")
{
    CADacomb::CAD::KernelSm              kernel;
    std::unique_ptr<CADacomb::CAD::Edge> line = kernel.getCurveBuilder().createLine(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 0.0, 10.0));

    CADacomb::CAD::SplineSampler sampler;
    sampler.build(*line, 16);

    CurvePort                        port;
    CADacomb::SceneGraph::OriginPort origin;
    port.setSampler(sampler);

    CHECK(port.getClassName() == "CurvePort");
    CHECK(port.getType() == "Base");
    CHECK(port.getDimensionCount() == 2);
    CHECK(port.getGender() == CADacomb::SceneGraph::PortGender::Female);
    CHECK(port.isCompatibleWith(origin));
    CHECK(port.getDefaultParameters() == std::vector<double>{ 0.0, 0.0 });

    glm::dmat4 mid = port.portToMatrix({ 0.5, 0.0 });
    CHECK(mid[3].x == Catch::Approx(0.0).margin(1e-6));
    CHECK(mid[3].y == Catch::Approx(0.0).margin(1e-6));
    CHECK(mid[3].z == Catch::Approx(5.0).margin(1e-6));

    std::vector<double> projected = port.matrixToPort(mid);
    REQUIRE(projected.size() == 2);
    CHECK(projected[0] == Catch::Approx(0.5).margin(1e-3));
    CHECK(projected[1] == Catch::Approx(0.0).margin(1e-6));

    CurvePort restored;
    restored.fromJson(port.toJson());
    glm::dmat4 restoredMid = restored.portToMatrix({ 0.5, 0.0 });
    CHECK(restoredMid[3].z == Catch::Approx(5.0).margin(1e-6));

    CHECK_THROWS_AS(port.portToMatrix({ 0.5 }), std::invalid_argument);
}
#endif
