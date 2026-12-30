#include "Resources/VectorGraphics/VectorGraphicsAssetRayPicker.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Core/Util/Ray.h"
#include "Core/Database/Project.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"
#include "Workspace/Selection/Picking/PickResult.h"

#include <cmath>
#include <glm/glm.hpp>

VectorGraphicsAssetRayPicker::VectorGraphicsAssetRayPicker() {}

VectorGraphicsAssetRayPicker::~VectorGraphicsAssetRayPicker() {}

void VectorGraphicsAssetRayPicker::setProject(const Project* newProject)
{
    project = newProject;
}

void VectorGraphicsAssetRayPicker::setRegion(const CADacomb::GUID& newRegionId)
{
    regionId = newRegionId;
}

CADacomb::AABB3 VectorGraphicsAssetRayPicker::getAABB(const Asset&) const
{
    if (!project || regionId.isEmpty())
    {
        return CADacomb::AABB3();
    }

    auto rect = std::dynamic_pointer_cast<const RectRegionAsset>(project->getAsset(regionId));
    if (!rect)
    {
        return CADacomb::AABB3();
    }

    const AABB2& bounds = rect->getBounds();
    return CADacomb::AABB3(glm::dvec3(bounds.getMin().x, bounds.getMin().y, -0.001), glm::dvec3(bounds.getMax().x, bounds.getMax().y, 0.001));
}

PickResult VectorGraphicsAssetRayPicker::pick(const CADacomb::Ray& ray, const Asset& asset) const
{
    PickResult result;
    if (!project || regionId.isEmpty())
    {
        return result;
    }

    auto rect = std::dynamic_pointer_cast<const RectRegionAsset>(project->getAsset(regionId));
    if (!rect)
    {
        return result;
    }

    const AABB2& bounds    = rect->getBounds();
    glm::dvec3   origin    = ray.getOrigin();
    glm::dvec3   direction = ray.getDirection();

    if (std::abs(direction.z) < 1e-9)
    {
        return result;
    }

    double t = -origin.z / direction.z;
    if (t < 0.0)
    {
        return result;
    }

    glm::dvec3 hitPoint = origin + direction * t;
    if (hitPoint.x >= bounds.getMin().x && hitPoint.x <= bounds.getMax().x && hitPoint.y >= bounds.getMin().y && hitPoint.y <= bounds.getMax().y)
    {
        result.setHit(asset.getId(), asset.getType(), t, hitPoint);
    }

    return result;
}

#ifdef ISTESTPROJECT
#include "Workspace/Selection/Picking/AssetPicker.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("VectorGraphicsAssetRayPicker/HitAndMissInRectRegion")
{
    Project project;
    auto    rect = std::make_shared<RectRegionAsset>();
    rect->setBounds(AABB2(glm::dvec2(-0.5, -0.25), glm::dvec2(2.5, 1.25)));
    project.addAsset(rect);

    auto svg = std::make_shared<VectorGraphicsResource>();
    project.addAsset(svg);
    REQUIRE(project.linkResource(rect->getId(), svg->getId(), "Planar"));

    VectorGraphicsAssetRayPicker picker;
    picker.setProject(&project);
    picker.setRegion(rect->getId());

    CADacomb::AABB3 aabb = picker.getAABB(*svg);
    CHECK(aabb.getMin().x == Catch::Approx(-0.5));
    CHECK(aabb.getMax().x == Catch::Approx(2.5));
    CHECK(aabb.getMin().y == Catch::Approx(-0.25));
    CHECK(aabb.getMax().y == Catch::Approx(1.25));

    CADacomb::Ray hitRay(glm::dvec3(2.0, 1.0, 5.0), glm::dvec3(0.0, 0.0, -1.0));
    PickResult    hitRes = picker.pick(hitRay, *svg);
    CHECK(hitRes.isHit());
    CHECK(hitRes.getDistance() == Catch::Approx(5.0));

    CADacomb::Ray missRay(glm::dvec3(-1.0, 0.0, 5.0), glm::dvec3(0.0, 0.0, -1.0));
    PickResult    missRes = picker.pick(missRay, *svg);
    CHECK_FALSE(missRes.isHit());

    rect->setVisible(false);
    REQUIRE(project.setAssetTransformation(rect->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 8.0, 0.0))));
    AssetPicker scenePicker;
    PickResult  sceneHit = scenePicker.pickRay(CADacomb::Ray(glm::dvec3(2.0, 9.0, 5.0), glm::dvec3(0.0, 0.0, -1.0)), project);
    REQUIRE(sceneHit.isHit());
    CHECK(sceneHit.getAssetGuid() == svg->getId());
    CHECK(sceneHit.getContextRegionGuid() == rect->getId());
}
#endif
