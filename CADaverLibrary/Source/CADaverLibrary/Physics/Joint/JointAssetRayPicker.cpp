#include "Physics/Joint/JointAssetRayPicker.h"

#include "Physics/Joint/JointAsset.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <cmath>
#include <glm/glm.hpp>

JointAssetRayPicker::JointAssetRayPicker() {}

JointAssetRayPicker::~JointAssetRayPicker() {}

CADacomb::AABB3 JointAssetRayPicker::getAABB(const Asset&) const
{
    return CADacomb::AABB3(glm::dvec3(-0.35), glm::dvec3(0.35));
}

PickResult JointAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    PickResult       result;
    const double     pickRadius = 0.28;
    const glm::dvec3 origin     = ray.getOrigin();
    const glm::dvec3 dir        = ray.getDirection();

    double a = glm::dot(dir, dir);
    if (a < 1e-12)
    {
        return result;
    }

    double b            = 2.0 * glm::dot(origin, dir);
    double c            = glm::dot(origin, origin) - pickRadius * pickRadius;
    double discriminant = b * b - 4.0 * a * c;
    if (discriminant < 0.0)
    {
        return result;
    }

    double sqrtDisc = std::sqrt(discriminant);
    double t0       = (-b - sqrtDisc) / (2.0 * a);
    double t1       = (-b + sqrtDisc) / (2.0 * a);
    double hitT     = t0 >= 0.0 ? t0 : t1;
    if (hitT < 0.0)
    {
        return result;
    }

    result.setHit(asset.getId(), asset.getType(), hitT, glm::dvec3(0.0));
    return result;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointAssetRayPicker/HitsJointHubAndMissesOutside")
{
    JointAsset          asset;
    JointAssetRayPicker picker;

    PickResult hit = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0)), asset);
    REQUIRE(hit.isHit());
    CHECK(hit.getDistance() == Catch::Approx(1.72).margin(1e-3));

    PickResult miss = picker.pick(CADacomb::Ray(glm::dvec3(-2.0, 1.0, 0.0), glm::dvec3(1.0, 0.0, 0.0)), asset);
    CHECK_FALSE(miss.isHit());
}
#endif
