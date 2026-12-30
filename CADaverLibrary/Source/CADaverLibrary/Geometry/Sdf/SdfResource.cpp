#include "Geometry/Sdf/SdfResource.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Math/Formula/Formula.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Geometry/Sdf/Ports/SdfAddPort.h"
#include "Geometry/Sdf/Ports/SdfIntersectPort.h"
#include "Geometry/Sdf/Ports/SdfSourcePort.h"
#include "Geometry/Sdf/Ports/SdfSubtractPort.h"
#include "Region/BoxRegionAsset.h"
#include "Region/Ports/VolumeSourcePort.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Gradient/GradientTargetPort.h"
#include "Resources/Material/MaterialTargetPort.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/NumberTargetPort.h"
#include "Resources/Number/TimeNumberAsset.h"

#include <algorithm>
#include <cassert>
#include <functional>
#include <glm/gtc/matrix_inverse.hpp>
#include <map>
#include <stdexcept>
#include <utility>

SdfResource::SdfResource()
{
    addPort(std::make_unique<VolumeSourcePort>());
    addPort(std::make_unique<MaterialTargetPort>());
    addPort(std::make_unique<SdfSourcePort>());
    addPort(std::make_unique<SdfAddPort>());
    addPort(std::make_unique<SdfSubtractPort>());
    addPort(std::make_unique<SdfIntersectPort>());
    addPort(std::make_unique<NumberTargetPort>());
    addPort(std::make_unique<GradientTargetPort>());
}

SdfResource::~SdfResource() {}

std::string SdfResource::getType() const
{
    return "Sdf";
}

std::string SdfResource::getDescription() const
{
    return "Asset: Sdf\nPurpose: Link-only signed distance field defined by a formula. Placed in 3D space by a host BoxRegionAsset via the Volume port, with CSG attach ports and optional linked "
           "Number "
           "and Gradient uniform ports.";
}

size_t SdfResource::getSizeInBytes() const
{
    const CADacomb::Formula& formula = sdf.getFormula();
    return sizeof(SdfResource) + formula.getName().size() + formula.getExpression().size() + formula.getHelper().size();
}

const CADacomb::Sdf& SdfResource::getSdf() const
{
    return sdf;
}

void SdfResource::setSdf(const CADacomb::Sdf& newSdf)
{
    sdf = newSdf;
    markModified();
}

const CADacomb::Formula& SdfResource::getFormula() const
{
    return sdf.getFormula();
}

void SdfResource::setFormula(const CADacomb::Formula& newFormula)
{
    sdf.setFormula(newFormula);
    markModified();
}

double SdfResource::getSmoothness() const
{
    return sdf.getSmoothness();
}

void SdfResource::setSmoothness(double newSmoothness)
{
    sdf.setSmoothness(newSmoothness);
    markModified();
}

CADacomb::Sdf SdfResource::resolveSdf(const Project& project, double currentTime, const CADacomb::GUID& regionId) const
{
    std::shared_ptr<const BoxRegionAsset> hostBox;
    if (!regionId.isEmpty())
    {
        hostBox = std::dynamic_pointer_cast<const BoxRegionAsset>(project.getAsset(regionId));
    }

    glm::dmat4                      contextTransform = hostBox ? (hostBox->getWorldTransform() * glm::inverse(getWorldTransform())) : glm::dmat4(1.0);
    std::unordered_set<std::string> visited;
    CADacomb::Sdf                   resolved = resolveSdfInContext(project, currentTime, contextTransform, visited);
    resolved.setAABB(hostBox ? hostBox->getBounds() : CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    return resolved;
}

CADacomb::Sdf SdfResource::resolveSdfInContext(const Project& project, double currentTime, const glm::dmat4& contextTransform, std::unordered_set<std::string>& visited) const
{
    CADacomb::Sdf resolved(sdf.getFormula(), sdf.getAABB());
    std::string   myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return resolved;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        visited.erase(myIdStr);
        return resolved;
    }

    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> numberSources;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> gradientSources;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> addSdfChildren;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> subtractSdfChildren;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> intersectSdfChildren;

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn)
        {
            continue;
        }

        if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            if (conn->getParentNodeId() == getId())
            {
                std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                if (parentPort && parentPort->getType() == "Sdf")
                {
                    std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                    if (childAsset && (std::dynamic_pointer_cast<const SdfResource>(childAsset) || std::dynamic_pointer_cast<const CurveSdfResource>(childAsset)))
                    {
                        if (parentPort->getClassName() == "SdfSubtractPort")
                        {
                            subtractSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                        else if (parentPort->getClassName() == "SdfIntersectPort")
                        {
                            intersectSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                        else
                        {
                            addSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                    }
                }
            }
            continue;
        }

        if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId;
        CADacomb::GUID otherNodeId;
        if (conn->getChildNodeId() == getId())
        {
            myPortId    = conn->getChildPortId();
            otherNodeId = conn->getParentNodeId();
        }
        else if (conn->getParentNodeId() == getId())
        {
            myPortId    = conn->getParentPortId();
            otherNodeId = conn->getChildNodeId();
        }
        else
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
        if (!myPort)
        {
            continue;
        }

        std::shared_ptr<const Asset> otherAsset = project.getAsset(otherNodeId);
        if (!otherAsset)
        {
            continue;
        }

        if (myPort->getType() == "Number")
        {
            numberSources.emplace_back(otherAsset->getId().toString(), otherAsset);
        }
        else if (myPort->getType() == "Gradient")
        {
            gradientSources.emplace_back(otherAsset->getId().toString(), otherAsset);
        }
    }

    auto sortByGuid = [](const auto& a, const auto& b) { return a.first < b.first; };
    std::sort(numberSources.begin(), numberSources.end(), sortByGuid);
    std::sort(gradientSources.begin(), gradientSources.end(), sortByGuid);
    std::sort(addSdfChildren.begin(), addSdfChildren.end(), sortByGuid);
    std::sort(subtractSdfChildren.begin(), subtractSdfChildren.end(), sortByGuid);
    std::sort(intersectSdfChildren.begin(), intersectSdfChildren.end(), sortByGuid);

    for (const auto& entry : numberSources)
    {
        if (auto constNum = std::dynamic_pointer_cast<const ConstantNumberAsset>(entry.second))
        {
            resolved.addNumber(constNum->getName(), constNum->getValue());
        }
        else if (auto timeNum = std::dynamic_pointer_cast<const TimeNumberAsset>(entry.second))
        {
            resolved.addNumber(timeNum->getName(), currentTime);
        }
    }

    for (const auto& entry : gradientSources)
    {
        if (auto grad = std::dynamic_pointer_cast<const GradientAsset>(entry.second))
        {
            resolved.addGradient(grad->getName(), grad->getGradient());
        }
    }

    glm::dmat4 myWorld        = getWorldTransform();
    auto       resolveChildFn = [&](const std::shared_ptr<const Asset>& childAsset, CADacomb::Sdf& outChildSdf) -> bool
    {
        if (visited.count(childAsset->getId().toString()) > 0)
        {
            return false;
        }
        if (auto childSdf = std::dynamic_pointer_cast<const SdfResource>(childAsset))
        {
            outChildSdf = childSdf->resolveSdfInContext(project, currentTime, contextTransform, visited);
            outChildSdf.setSmoothness(childSdf->getSmoothness());
            outChildSdf.setEnabled(childSdf->getVisible());
            return true;
        }
        if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfResource>(childAsset))
        {
            outChildSdf = childCurveSdf->resolveSdfInContext(project, currentTime, contextTransform, visited);
            outChildSdf.setSmoothness(childCurveSdf->getSmoothness());
            outChildSdf.setEnabled(childCurveSdf->getVisible());
            return true;
        }
        return false;
    };

    for (const auto& entry : addSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.addChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }
    for (const auto& entry : subtractSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.subtractChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }
    for (const auto& entry : intersectSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.intersectChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }

    visited.erase(myIdStr);
    return resolved;
}

std::vector<CADacomb::GUID> SdfResource::getLinkedInputAssetIds(const Project& project) const
{
    std::unordered_set<std::string> visited;
    std::vector<CADacomb::GUID>     linkedIds;
    collectLinkedInputAssetIds(project, visited, linkedIds);
    return linkedIds;
}

void SdfResource::collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const
{
    std::string myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn)
        {
            continue;
        }

        if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            if (conn->getParentNodeId() == getId())
            {
                std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                if (parentPort && parentPort->getType() == "Sdf")
                {
                    std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                    if (childAsset && visited.count(childAsset->getId().toString()) == 0)
                    {
                        if (auto childSdf = std::dynamic_pointer_cast<const SdfResource>(childAsset))
                        {
                            outIds.push_back(childSdf->getId());
                            childSdf->collectLinkedInputAssetIds(project, visited, outIds);
                        }
                        else if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfResource>(childAsset))
                        {
                            outIds.push_back(childCurveSdf->getId());
                            for (const CADacomb::GUID& nested : childCurveSdf->getLinkedInputAssetIds(project))
                            {
                                if (visited.insert(nested.toString()).second)
                                {
                                    outIds.push_back(nested);
                                }
                            }
                        }
                    }
                }
            }
            continue;
        }

        if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId;
        CADacomb::GUID otherNodeId;
        if (conn->getChildNodeId() == getId())
        {
            myPortId    = conn->getChildPortId();
            otherNodeId = conn->getParentNodeId();
        }
        else if (conn->getParentNodeId() == getId())
        {
            myPortId    = conn->getParentPortId();
            otherNodeId = conn->getChildNodeId();
        }
        else
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
        if (myPort && (myPort->getType() == "Number" || myPort->getType() == "Gradient"))
        {
            if (visited.insert(otherNodeId.toString()).second)
            {
                outIds.push_back(otherNodeId);
            }
        }
    }
}

nlohmann::json SdfResource::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    json["AssetData"] = {
        {    "Version",                         1 },
        {    "Formula", sdf.getFormula().toJson() },
        { "Smoothness",       sdf.getSmoothness() }
    };
    return json;
}

void SdfResource::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    sdf.setFormula(CADacomb::Formula::fromJson(assetData.at("Formula")));
    sdf.setSmoothness(assetData.at("Smoothness").get<double>());

    markModified();
}

Polyglot::Node SdfResource::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getFormula"]    = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getFormula().toJson()); });
    api["getSmoothness"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getSmoothness()); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("SdfResource/PortsDefaultStateAndRevision")
{
    SdfResource asset;
    CHECK(asset.getType() == "Sdf");
    CHECK(asset.getSizeInBytes() >= sizeof(SdfResource));
    CHECK(asset.getFormula().getInputCount() == 3);
    CHECK(asset.getFormula().getOutputCount() == 1);

    bool hasVolume   = false;
    bool hasSdfPort  = false;
    bool hasOrigin   = false;
    bool hasChildren = false;
    for (const auto& port : asset.getPorts())
    {
        if (port->getType() == "Volume")
        {
            hasVolume = true;
        }
        if (port->getType() == "Sdf")
        {
            hasSdfPort = true;
        }
        if (port->getName() == "Origin")
        {
            hasOrigin = true;
        }
        if (port->getName() == "Children")
        {
            hasChildren = true;
        }
    }
    CHECK(hasVolume);
    CHECK(hasSdfPort);
    CHECK_FALSE(hasOrigin);
    CHECK_FALSE(hasChildren);

    size_t            rev0 = asset.getRevision();
    CADacomb::Formula f;
    f.setName("boxSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.25;");
    asset.setFormula(f);
    CHECK(asset.getRevision() > rev0);

    size_t rev1 = asset.getRevision();
    asset.setSmoothness(0.15);
    CHECK(asset.getRevision() > rev1);
}

TEST_CASE("SdfResource/JsonRoundTrip")
{
    SdfResource original;
    original.setName("TorusField");

    CADacomb::Formula f;
    f.setName("sphereSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float radius() { return 0.5; }");
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - radius();");
    original.setFormula(f);
    original.setSmoothness(0.2);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    SdfResource restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "TorusField");
    CHECK(restored.getFormula().getName() == "sphereSdf");
    CHECK(restored.getFormula().getHelper() == "float radius() { return 0.5; }");
    CHECK(restored.getFormula().getExpression() == f.getExpression());
    CHECK(restored.getSmoothness() == Catch::Approx(0.2));
}

TEST_CASE("SdfResource/ResolvesCsgChildrenInTranslatedBoxRegion")
{
    Project project;
    auto    graph = project.getSceneGraph().lock();
    REQUIRE(graph != nullptr);

    auto box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-2.0), glm::dvec3(2.0)));
    project.addAsset(box);
    REQUIRE(project.setAssetTransformation(box->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0))));

    auto base = std::make_shared<SdfResource>();
    base->setName("Base");
    CADacomb::Formula fBase = base->getFormula();
    fBase.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.5;");
    base->setFormula(fBase);
    project.addAsset(base);

    auto bump = std::make_shared<SdfResource>();
    bump->setName("Bump");
    CADacomb::Formula fBump = bump->getFormula();
    fBump.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.3;");
    bump->setFormula(fBump);
    project.addAsset(bump);

    auto notch = std::make_shared<SdfResource>();
    notch->setName("Notch");
    CADacomb::Formula fNotch = notch->getFormula();
    fNotch.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.25;");
    notch->setFormula(fNotch);
    project.addAsset(notch);

    REQUIRE(project.linkResource(box->getId(), base->getId(), "Volume"));

    CADacomb::GUID addPortId;
    CADacomb::GUID subPortId;
    CADacomb::GUID bumpSrcId;
    CADacomb::GUID notchSrcId;
    for (const auto& port : base->getPorts())
    {
        if (port->getClassName() == "SdfAddPort")
        {
            addPortId = port->getId();
        }
        if (port->getClassName() == "SdfSubtractPort")
        {
            subPortId = port->getId();
        }
    }
    for (const auto& port : bump->getPorts())
    {
        if (port->getClassName() == "SdfSourcePort")
        {
            bumpSrcId = port->getId();
        }
    }
    for (const auto& port : notch->getPorts())
    {
        if (port->getClassName() == "SdfSourcePort")
        {
            notchSrcId = port->getId();
        }
    }

    CADacomb::SceneGraph::PortConnection addConn;
    addConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    addConn.setParentNodeId(base->getId());
    addConn.setParentPortId(addPortId);
    addConn.setChildNodeId(bump->getId());
    addConn.setChildPortId(bumpSrcId);
    addConn.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(1.2, 0.0, 0.0)));
    REQUIRE(graph->connect(addConn));

    CADacomb::SceneGraph::PortConnection subConn;
    subConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    subConn.setParentNodeId(base->getId());
    subConn.setParentPortId(subPortId);
    subConn.setChildNodeId(notch->getId());
    subConn.setChildPortId(notchSrcId);
    subConn.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(-0.5, 0.0, 0.0)));
    REQUIRE(graph->connect(subConn));

    CADacomb::Sdf resolved = base->resolveSdf(project, 0.0, box->getId());
    CHECK(resolved.getAABB().getMax().x == Catch::Approx(2.0));

    CADacomb::FormulaLuaEvaluator eval;
    std::string                   err;
    REQUIRE(eval.compile(resolved.toStandaloneFormula(), err));

    // Inside base sphere center (box local origin).
    CHECK(eval.evaluateSingle3D(0.0, 0.0, 0.0) < -0.2);
    // Inside added bump at local x = +1.2.
    CHECK(eval.evaluateSingle3D(1.2, 0.0, 0.0) < -0.2);
    // Carved outside by subtracted notch at local x = -0.5.
    CHECK(eval.evaluateSingle3D(-0.5, 0.0, 0.0) > 0.2);
}
#endif
