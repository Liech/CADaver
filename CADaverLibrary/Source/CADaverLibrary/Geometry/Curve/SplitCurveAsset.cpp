#include "Geometry/Curve/SplitCurveAsset.h"
#include "CADacomb/Geometry/CAD/Curve/CurveSplitter.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Curve/CurveSourcePort.h"
#include "Geometry/Curve/CurveTargetPort.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Gradient/GradientTargetPort.h"
#include <functional>
#include <map>

#include <algorithm>
#include <cassert>
#include <stdexcept>

SplitCurveAsset::SplitCurveAsset()
{
    addPort(std::make_unique<CurveTargetPort>());
    addPort(std::make_unique<CurveSourcePort>());
    addPort(std::make_unique<GradientTargetPort>());
}

SplitCurveAsset::~SplitCurveAsset() {}

std::string SplitCurveAsset::getType() const
{
    return "SplitCurve";
}

std::string SplitCurveAsset::getDescription() const
{
    return "Asset: SplitCurve\nPurpose: Splits curves into sub-curves. Link-only asset that consumes one or more curves and an optional spacing Gradient and outputs the resulting split sub-curves.";
}

size_t SplitCurveAsset::getSizeInBytes() const
{
    return sizeof(SplitCurveAsset) + getName().capacity();
}

CADacomb::CAD::CurveSplitMode SplitCurveAsset::getSplitMode() const
{
    return splitMode;
}

void SplitCurveAsset::setSplitMode(CADacomb::CAD::CurveSplitMode newMode)
{
    splitMode = newMode;
    markModified();
}

size_t SplitCurveAsset::getCount() const
{
    return count;
}

void SplitCurveAsset::setCount(size_t newCount)
{
    count = std::max<size_t>(newCount, 1);
    markModified();
}

double SplitCurveAsset::getDistance() const
{
    return distance;
}

void SplitCurveAsset::setDistance(double newDistance)
{
    distance = std::max(newDistance, 1e-4);
    markModified();
}

std::vector<CADacomb::CAD::SplineSampler> SplitCurveAsset::evaluateCurves(const Project& project) const
{
    std::unordered_set<std::string> visited;
    return evaluateCurvesInternal(project, visited);
}

std::shared_ptr<const Asset> SplitCurveAsset::findLinkedCurveSource(const Project& project) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return nullptr;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getChildNodeId() == getId())
        {
            std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(conn->getChildPortId()).lock();
            if (myPort && myPort->getType() == "Curve")
            {
                return project.getAsset(conn->getParentNodeId());
            }
        }
    }

    return nullptr;
}

std::shared_ptr<const GradientAsset> SplitCurveAsset::findLinkedGradient(const Project& project) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return nullptr;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId;
        CADacomb::GUID otherNodeId;
        if (conn->getParentNodeId() == getId())
        {
            myPortId    = conn->getParentPortId();
            otherNodeId = conn->getChildNodeId();
        }
        else if (conn->getChildNodeId() == getId())
        {
            myPortId    = conn->getChildPortId();
            otherNodeId = conn->getParentNodeId();
        }
        else
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
        if (myPort && myPort->getType() == "Gradient")
        {
            auto gradAsset = std::dynamic_pointer_cast<const GradientAsset>(project.getAsset(otherNodeId));
            if (gradAsset)
            {
                return gradAsset;
            }
        }
    }

    return nullptr;
}

glm::dmat4 SplitCurveAsset::resolveSourceWorldTransform(const Project& project) const
{
    std::unordered_set<std::string> visited;
    return resolveSourceWorldTransformInternal(project, visited);
}

size_t SplitCurveAsset::computeInputSignature(const Project& project) const
{
    std::unordered_set<std::string> visited;
    return computeInputSignatureInternal(project, visited);
}

std::vector<CADacomb::CAD::SplineSampler> SplitCurveAsset::evaluateCurvesInternal(const Project& project, std::unordered_set<std::string>& visited) const
{
    std::string myId = getId().toString();
    if (!visited.insert(myId).second)
    {
        return {};
    }

    std::shared_ptr<const Asset> linkedCurve = findLinkedCurveSource(project);
    if (!linkedCurve)
    {
        return {};
    }

    std::vector<CADacomb::CAD::SplineSampler> inputCurves;
    if (auto curveAsset = std::dynamic_pointer_cast<const CurveAsset>(linkedCurve))
    {
        if (curveAsset->getSampler().getLength() > 1e-12)
        {
            inputCurves.push_back(curveAsset->getSampler());
        }
    }
    else if (auto upstreamSplit = std::dynamic_pointer_cast<const SplitCurveAsset>(linkedCurve))
    {
        inputCurves = upstreamSplit->evaluateCurvesInternal(project, visited);
    }

    if (inputCurves.empty())
    {
        return {};
    }

    std::shared_ptr<const GradientAsset>      linkedGradient = findLinkedGradient(project);
    std::vector<CADacomb::CAD::SplineSampler> outputCurves;
    for (const CADacomb::CAD::SplineSampler& sampler : inputCurves)
    {
        std::vector<CADacomb::CAD::SplineSampler> split;
        if (splitMode == CADacomb::CAD::CurveSplitMode::FixedCount)
        {
            if (linkedGradient)
            {
                split = CADacomb::CAD::CurveSplitter::splitByCount(sampler, count, linkedGradient->getGradient());
            }
            else
            {
                split = CADacomb::CAD::CurveSplitter::splitByCount(sampler, count);
            }
        }
        else
        {
            if (linkedGradient)
            {
                split = CADacomb::CAD::CurveSplitter::splitByDistance(sampler, distance, linkedGradient->getGradient());
            }
            else
            {
                split = CADacomb::CAD::CurveSplitter::splitByDistance(sampler, distance);
            }
        }

        for (CADacomb::CAD::SplineSampler& sub : split)
        {
            outputCurves.push_back(std::move(sub));
        }
    }

    return outputCurves;
}

glm::dmat4 SplitCurveAsset::resolveSourceWorldTransformInternal(const Project& project, std::unordered_set<std::string>& visited) const
{
    std::string myId = getId().toString();
    if (!visited.insert(myId).second)
    {
        return glm::dmat4(1.0);
    }

    std::shared_ptr<const Asset> linkedCurve = findLinkedCurveSource(project);
    if (!linkedCurve)
    {
        return glm::dmat4(1.0);
    }

    if (auto curveAsset = std::dynamic_pointer_cast<const CurveAsset>(linkedCurve))
    {
        return curveAsset->getWorldTransform();
    }
    if (auto upstreamSplit = std::dynamic_pointer_cast<const SplitCurveAsset>(linkedCurve))
    {
        return upstreamSplit->resolveSourceWorldTransformInternal(project, visited);
    }
    return glm::dmat4(1.0);
}

size_t SplitCurveAsset::computeInputSignatureInternal(const Project& project, std::unordered_set<std::string>& visited) const
{
    std::string myId = getId().toString();
    if (!visited.insert(myId).second)
    {
        return 0;
    }

    size_t sig = getRevision() * 1315423911u;

    std::shared_ptr<const Asset> linkedCurve = findLinkedCurveSource(project);
    if (linkedCurve)
    {
        sig ^= std::hash<std::string>{}(linkedCurve->getId().toString()) + 0x9e3779b9u + (sig << 6) + (sig >> 2);
        if (auto upstreamSplit = std::dynamic_pointer_cast<const SplitCurveAsset>(linkedCurve))
        {
            sig ^= upstreamSplit->computeInputSignatureInternal(project, visited) + 0x9e3779b9u + (sig << 6) + (sig >> 2);
        }
        else
        {
            sig ^= linkedCurve->getRevision() + 0x9e3779b9u + (sig << 6) + (sig >> 2);
        }
    }

    std::shared_ptr<const GradientAsset> linkedGradient = findLinkedGradient(project);
    if (linkedGradient)
    {
        sig ^= std::hash<std::string>{}(linkedGradient->getId().toString()) + 0x9e3779b9u + (sig << 6) + (sig >> 2);
        sig ^= linkedGradient->getRevision() + 0x9e3779b9u + (sig << 6) + (sig >> 2);
    }

    return sig;
}

nlohmann::json SplitCurveAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);
    json["AssetData"]   = {
        {   "Version",                           1 },
        { "SplitMode", static_cast<int>(splitMode) },
        {     "Count",                       count },
        {  "Distance",                    distance }
    };
    return json;
}

void SplitCurveAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    splitMode = static_cast<CADacomb::CAD::CurveSplitMode>(assetData.at("SplitMode").get<int>());
    count     = std::max<size_t>(assetData.at("Count").get<size_t>(), 1);
    distance  = std::max(assetData.at("Distance").get<double>(), 1e-4);
    markModified();
}

Polyglot::Node SplitCurveAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getSplitMode"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(modeToString(splitMode)); });
    api["getCount"]     = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(count)); });
    api["getDistance"]  = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(distance); });
    return Polyglot::Node(api);
}

std::string SplitCurveAsset::modeToString(CADacomb::CAD::CurveSplitMode mode)
{
    if (mode == CADacomb::CAD::CurveSplitMode::Distance)
    {
        return "Distance";
    }
    return "FixedCount";
}

CADacomb::CAD::CurveSplitMode SplitCurveAsset::modeFromString(const std::string& modeString)
{
    if (modeString == "Distance")
    {
        return CADacomb::CAD::CurveSplitMode::Distance;
    }
    return CADacomb::CAD::CurveSplitMode::FixedCount;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SplitCurveAsset/PortsEvaluationAndJsonRoundTrip")
{
    Project project;

    auto curve = std::make_shared<CurveAsset>();
    curve->setName("SpineCurve");
    curve->setCurveData(CurveKind::Line, { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(0.0, 0.0, 10.0) }, false, true);
    project.addAsset(curve);

    auto split = std::make_shared<SplitCurveAsset>();
    split->setName("SpineSplit");
    split->setSplitMode(CADacomb::CAD::CurveSplitMode::FixedCount);
    split->setCount(4);
    project.addAsset(split);

    REQUIRE(split->getPorts().size() == 3);
    REQUIRE(project.linkResource(curve->getId(), split->getId(), "Curve"));

    std::vector<CADacomb::CAD::SplineSampler> curves = split->evaluateCurves(project);
    REQUIRE(curves.size() == 4);
    CHECK(curves[0].getLength() == Catch::Approx(2.5).margin(1e-4));

    auto gradient = std::make_shared<GradientAsset>();
    gradient->setName("SplitSpacing");
    CADacomb::Interpolation::Gradient gradData;
    gradData.setInterpolation(CADacomb::Interpolation::InterpolationCurve::Linear);
    gradData.addStop(0.0, 3.0);
    gradData.addStop(1.0, 1.0);
    gradient->setGradient(gradData);
    project.addAsset(gradient);
    REQUIRE(project.linkResource(split->getId(), gradient->getId(), "Gradient"));

    std::vector<CADacomb::CAD::SplineSampler> weightedCurves = split->evaluateCurves(project);
    REQUIRE(weightedCurves.size() == 4);
    CHECK(weightedCurves[0].getLength() > weightedCurves[3].getLength());

    split->setSplitMode(CADacomb::CAD::CurveSplitMode::Distance);
    split->setDistance(3.0);
    std::vector<CADacomb::CAD::SplineSampler> distCurves = split->evaluateCurves(project);
    REQUIRE(distCurves.size() >= 2);
    CHECK(distCurves[0].getLength() == Catch::Approx(9.0).margin(1e-4));
    CHECK(distCurves.back().getTransform(1.0)[3].z == Catch::Approx(10.0).margin(1e-4));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = split->toJson(store);

    SplitCurveAsset restored;
    restored.fromJson(json, store);
    CHECK(restored.getId() == split->getId());
    CHECK(restored.getSplitMode() == CADacomb::CAD::CurveSplitMode::Distance);
    CHECK(restored.getDistance() == Catch::Approx(3.0));
}
#endif
