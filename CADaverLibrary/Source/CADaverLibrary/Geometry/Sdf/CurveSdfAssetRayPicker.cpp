#include "Geometry/Sdf/CurveSdfAssetRayPicker.h"

#include "CADacomb/Core/Util/Ray.h"
#include "CADacomb/Math/Formula/FormulaLuaEvaluator.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/CurveSdfResource.h"
#include "Region/BoxRegionAsset.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace
{
    struct CachedEvaluator
    {
        std::string                                    helper;
        std::string                                    expression;
        std::shared_ptr<CADacomb::FormulaLuaEvaluator> evaluator;
    };

    std::mutex                              cacheMutex;
    std::map<std::string, CachedEvaluator>& getCache()
    {
        static std::map<std::string, CachedEvaluator> cache;
        return cache;
    }

    // Compiling the generated curve formula is expensive, so reuse the evaluator while the generated source is unchanged.
    std::shared_ptr<CADacomb::FormulaLuaEvaluator> getEvaluator(const std::string& key, const CADacomb::Formula& formula)
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        CachedEvaluator&            entry = getCache()[key];
        if (entry.evaluator && entry.helper == formula.getHelper() && entry.expression == formula.getExpression())
        {
            return entry.evaluator;
        }

        auto        evaluator = std::make_shared<CADacomb::FormulaLuaEvaluator>();
        std::string error;
        if (!evaluator->compile(formula, error))
        {
            entry = CachedEvaluator();
            return nullptr;
        }
        entry.helper     = formula.getHelper();
        entry.expression = formula.getExpression();
        entry.evaluator  = evaluator;
        return evaluator;
    }
}

CurveSdfAssetRayPicker::CurveSdfAssetRayPicker() {}

CurveSdfAssetRayPicker::~CurveSdfAssetRayPicker() {}

void CurveSdfAssetRayPicker::setProject(const Project* newProject)
{
    project = newProject;
}

void CurveSdfAssetRayPicker::setRegion(const CADacomb::GUID& newRegionId)
{
    regionId = newRegionId;
}

bool CurveSdfAssetRayPicker::intersectAABBInterval(const CADacomb::Ray& ray, const CADacomb::AABB3& aabb, double& outNear, double& outFar)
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

CADacomb::AABB3 CurveSdfAssetRayPicker::getAABB(const Asset&) const
{
    if (!project || regionId.isEmpty())
    {
        return CADacomb::AABB3();
    }
    if (auto box = std::dynamic_pointer_cast<const BoxRegionAsset>(project->getAsset(regionId)))
    {
        return box->getBounds();
    }
    return CADacomb::AABB3();
}

PickResult CurveSdfAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    PickResult result;
    if (!project || regionId.isEmpty())
    {
        return result;
    }

    const auto&   curveSdf = static_cast<const CurveSdfResource&>(asset);
    CADacomb::Sdf resolved = curveSdf.resolveSdf(*project, 0.0, regionId);

    double tNear = 0.0;
    double tFar  = 0.0;
    if (!intersectAABBInterval(ray, resolved.getAABB(), tNear, tFar))
    {
        return result;
    }

    std::shared_ptr<CADacomb::FormulaLuaEvaluator> evaluator = getEvaluator(asset.getId().toString(), resolved.toStandaloneFormula());
    if (!evaluator)
    {
        return result;
    }

    const int    maxSteps   = 128;
    const double hitEpsilon = 1e-3;
    double       t          = tNear;
    glm::dvec3   origin     = ray.getOrigin();
    glm::dvec3   direction  = ray.getDirection();

    for (int step = 0; step < maxSteps && t <= tFar; step++)
    {
        glm::dvec3         p      = origin + direction * t;
        std::vector<float> output = evaluator->evaluate({ static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z) });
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

        // Curve distance fields may be only approximately Lipschitz; step conservatively.
        t += std::max(dist * 0.8, 1e-3);
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "Geometry/Curve/CurveAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CurveSdfAssetRayPicker/HitsTubeAlongLinkedCurve")
{
    Project project;

    auto curveAsset = std::make_shared<CurveAsset>();
    curveAsset->setCurveData(CurveKind::Polyline, { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(4.0, 0.0, 0.0) }, false, false);
    project.addAsset(curveAsset);

    auto box = std::make_shared<BoxRegionAsset>();
    box->setBounds(CADacomb::AABB3(glm::dvec3(-1.0, -1.0, -1.0), glm::dvec3(5.0, 1.0, 1.0)));
    project.addAsset(box);

    auto curveSdf = std::make_shared<CurveSdfResource>();
    project.addAsset(curveSdf);
    REQUIRE(project.linkResource(box->getId(), curveSdf->getId(), "Volume"));
    REQUIRE(project.linkResource(curveAsset->getId(), curveSdf->getId(), "Curve"));

    CurveSdfAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(box->getId());

    CADacomb::AABB3 aabb = picker.getAABB(*curveSdf);
    CHECK(aabb.getMax().x > 3.9);

    PickResult hit = picker.pick(CADacomb::Ray(glm::dvec3(2.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), *curveSdf);
    CHECK(hit.isHit());

    PickResult miss = picker.pick(CADacomb::Ray(glm::dvec3(2.0, 0.4, 5.0), glm::dvec3(0.0, 0.0, -1.0)), *curveSdf);
    CHECK_FALSE(miss.isHit());
}
#endif
