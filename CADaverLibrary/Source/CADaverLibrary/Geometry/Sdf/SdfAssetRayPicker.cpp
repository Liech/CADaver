#include "Geometry/Sdf/SdfAssetRayPicker.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/SdfResource.h"
#include "Region/BoxRegionAsset.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <algorithm>
#include <cmath>
#include <limits>

SdfAssetRayPicker::SdfAssetRayPicker() {}

SdfAssetRayPicker::~SdfAssetRayPicker() {}

void SdfAssetRayPicker::setProject(const Project* newProject)
{
    project = newProject;
}

void SdfAssetRayPicker::setRegion(const CADacomb::GUID& newRegionId)
{
    regionId = newRegionId;
}

bool SdfAssetRayPicker::tryGetRegionBounds(CADacomb::AABB3& outBounds) const
{
    if (!project || regionId.isEmpty())
    {
        return false;
    }

    auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project->getAsset(regionId));
    if (!box)
    {
        return false;
    }

    outBounds = box->getBounds();
    return true;
}

CADacomb::AABB3 SdfAssetRayPicker::getAABB(const Asset&) const
{
    CADacomb::AABB3 bounds;
    if (tryGetRegionBounds(bounds))
    {
        return bounds;
    }
    return CADacomb::AABB3();
}

bool SdfAssetRayPicker::intersectAABBInterval(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outNear, double& outFar)
{
    const glm::dvec3& origin = ray.getOrigin();
    const glm::dvec3& dir    = ray.getDirection();
    const glm::dvec3& boxMin = aabb.getMin();
    const glm::dvec3& boxMax = aabb.getMax();

    double tNear = -std::numeric_limits<double>::infinity();
    double tFar  = std::numeric_limits<double>::infinity();

    for (int axis = 0; axis < 3; axis++)
    {
        if (std::abs(dir[axis]) < 1e-12)
        {
            if (origin[axis] < boxMin[axis] || origin[axis] > boxMax[axis])
            {
                return false;
            }
        }
        else
        {
            double invD = 1.0 / dir[axis];
            double t0   = (boxMin[axis] - origin[axis]) * invD;
            double t1   = (boxMax[axis] - origin[axis]) * invD;
            if (t0 > t1)
            {
                std::swap(t0, t1);
            }
            tNear = std::max(tNear, t0);
            tFar  = std::min(tFar, t1);
            if (tNear > tFar)
            {
                return false;
            }
        }
    }

    if (tFar < 0.0)
    {
        return false;
    }

    outNear = std::max(0.0, tNear);
    outFar  = tFar;
    return true;
}

PickResult SdfAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    PickResult result;
    if (!project || regionId.isEmpty())
    {
        return result;
    }

    const auto&   sdfResource = static_cast<const SdfResource&>(asset);
    CADacomb::Sdf resolved    = sdfResource.resolveSdf(*project, 0.0, regionId);

    double tNear = 0.0;
    double tFar  = 0.0;
    if (!intersectAABBInterval(ray, resolved.getAABB(), tNear, tFar))
    {
        return result;
    }

    CADacomb::FormulaLuaEvaluator evaluator;
    std::string                   error;
    if (!evaluator.compile(resolved.toStandaloneFormula(), error))
    {
        return result;
    }

    const int    maxSteps   = 128;
    const double hitEpsilon = 1e-4;
    double       t          = tNear;
    glm::dvec3   origin     = ray.getOrigin();
    glm::dvec3   direction  = ray.getDirection();

    for (int step = 0; step < maxSteps && t <= tFar; step++)
    {
        glm::dvec3         p      = origin + direction * t;
        std::vector<float> output = evaluator.evaluate({ static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z) });
        if (output.empty())
        {
            return result;
        }

        double dist = static_cast<double>(output[0]);
        if (dist <= hitEpsilon)
        {
            result.setHit(asset.getId(), asset.getType(), t, p);
            return result;
        }

        t += dist;
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Resources/Number/ConstantNumberAsset.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("SdfAssetRayPicker/HitsSphereAndMissesOutside")
{
    Project project;
    auto    box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    project.addAsset(box);

    auto asset = std::make_shared<SdfResource>();
    project.addAsset(asset);
    REQUIRE(project.linkResource(box->getId(), asset->getId(), "Volume"));

    SdfAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    PickResult hit = picker.pick(CADacomb::Ray(glm::dvec3(-3.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    REQUIRE(hit.isHit());
    CHECK(hit.getDistance() == Catch::Approx(2.5).margin(1e-3));
    CHECK(hit.getHitPoint().x == Catch::Approx(-0.5).margin(1e-3));

    PickResult miss = picker.pick(CADacomb::Ray(glm::dvec3(-3.0, 0.8, 0.0), glm::dvec3(1.0, 0.0, 0.0)), *asset);
    CHECK_FALSE(miss.isHit());
}

TEST_CASE("SdfAssetRayPicker/ResolvesUniformsAndCsgSubtract")
{
    Project project;
    auto    graph = project.getSceneGraph().lock();
    REQUIRE(graph != nullptr);

    auto box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0), glm::dvec3(1.0)));
    project.addAsset(box);

    auto radius = std::make_shared<ConstantNumberAsset>();
    radius->setName("baseRadius");
    radius->setValue(0.6);
    project.addAsset(radius);

    auto baseSdf = std::make_shared<SdfResource>();
    baseSdf->setName("BaseSphere");
    CADacomb::Formula baseFormula = baseSdf->getFormula();
    baseFormula.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - baseRadius;");
    baseSdf->setFormula(baseFormula);
    project.addAsset(baseSdf);

    auto holeSdf = std::make_shared<SdfResource>();
    holeSdf->setName("Hole");
    CADacomb::Formula holeFormula = holeSdf->getFormula();
    holeFormula.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.35;");
    holeSdf->setFormula(holeFormula);
    project.addAsset(holeSdf);

    REQUIRE(project.linkResource(box->getId(), baseSdf->getId(), "Volume"));
    REQUIRE(project.linkResource(baseSdf->getId(), radius->getId(), "Number"));

    CADacomb::GUID subtractPortId;
    CADacomb::GUID childPortId;
    for (const auto& port : baseSdf->getPorts())
    {
        if (port->getClassName() == "SdfSubtractPort")
        {
            subtractPortId = port->getId();
        }
    }
    for (const auto& port : holeSdf->getPorts())
    {
        if (port->getClassName() == "SdfSourcePort")
        {
            childPortId = port->getId();
        }
    }
    REQUIRE_FALSE(subtractPortId.isEmpty());
    REQUIRE_FALSE(childPortId.isEmpty());

    CADacomb::SceneGraph::PortConnection csgConn;
    csgConn.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    csgConn.setParentNodeId(baseSdf->getId());
    csgConn.setParentPortId(subtractPortId);
    csgConn.setChildNodeId(holeSdf->getId());
    csgConn.setChildPortId(childPortId);
    csgConn.setLocalOffset(glm::translate(glm::dmat4(1.0), glm::dvec3(-0.6, 0.0, 0.0)));
    REQUIRE(graph->connect(csgConn));

    SdfAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    // Ray along -X side hits the carved hole cavity instead of the outer -0.6 surface.
    PickResult carvedHit = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0)), *baseSdf);
    REQUIRE(carvedHit.isHit());
    CHECK(carvedHit.getHitPoint().x == Catch::Approx(-0.25).margin(5e-3));

    // Ray along +X side hits the uncut outer sphere at x = +0.6.
    PickResult solidHit = picker.pick(CADacomb::Ray(glm::dvec3(2.0, 0.0, 0.0), glm::dvec3(-1.0, 0.0, 0.0)), *baseSdf);
    REQUIRE(solidHit.isHit());
    CHECK(solidHit.getHitPoint().x == Catch::Approx(0.6).margin(5e-3));
}
#endif
