#include "Geometry/Cad/CadAssetSaver.h"

#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Core/Util/ProgressBar.h"
#include "Geometry/Cad/CadAsset.h"
#include "Core/Utility/IOValueGrabber.h"

#include <sstream>
#include <vector>

CadAssetSaver::CadAssetSaver() {}

CadAssetSaver::~CadAssetSaver() {}

bool CadAssetSaver::save(const Asset& asset, const Polyglot::Node& destination) const
{
    CADacomb::ProgressBar bar(2, "Saving STEP asset");
    if (bar.isCanceled())
    {
        return false;
    }

    const auto&             cadAsset = static_cast<const CadAsset&>(asset);
    CADacomb::CAD::KernelSm kernel;

    if (IOValueGrabber::isFunction(destination))
    {
        std::ostringstream stream(std::ios::binary);
        kernel.getStepIO().saveStepStream(cadAsset.getCadShape(), stream, cadAsset.getName());
        bar.addProgress(1);
        if (bar.isCanceled())
        {
            return false;
        }

        std::string          stepStr = stream.str();
        std::vector<uint8_t> bytes(stepStr.begin(), stepStr.end());
        if (!IOValueGrabber::deliverBytes(destination, bytes))
        {
            return false;
        }
        bar.addProgress(1);
        return true;
    }

    if (IOValueGrabber::isFilePath(destination))
    {
        std::string targetPath = IOValueGrabber::grabFilePath(destination);
        if (targetPath.empty())
        {
            targetPath = cadAsset.getName() + ".step";
        }
        kernel.getStepIO().saveStepFile(cadAsset.getCadShape(), targetPath, cadAsset.getName());
        bar.addProgress(1);
        if (bar.isCanceled())
        {
            return false;
        }
        bar.addProgress(1);
        return true;
    }

    return false;
}

#ifdef ISTESTPROJECT
#include "Core/Database/Project.h"
#include "Geometry/Cad/CadAssetLoader.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("CadAssetSaver/SavesStepInLocalCoordinates")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 2.0, 2.0));

    Project project;
    auto    asset = std::make_shared<CadAsset>();
    asset->setName("Box");
    asset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));
    project.addAsset(asset);
    project.setAssetTransformation(asset->getId(), glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 20.0, 30.0)));

    std::vector<uint8_t> savedBytes;
    Polyglot::Node       destCallback(std::function<Polyglot::Node(const Polyglot::Node&)>(
      [&savedBytes](const Polyglot::Node& data) -> Polyglot::Node
      {
          savedBytes = data.asBinary();
          return Polyglot::Node(true);
      }));

    CadAssetSaver saver;
    REQUIRE(saver.save(*asset, destCallback));
    REQUIRE_FALSE(savedBytes.empty());

    CadAssetLoader loader;
    auto           loaded = std::dynamic_pointer_cast<CadAsset>(loader.load("LoadedBox", Polyglot::Node(savedBytes)));
    REQUIRE(loaded != nullptr);
    CADacomb::AABB3 exportedBounds = loaded->getCadShape().getAABB();
    CHECK(exportedBounds.getMin().x == Catch::Approx(0.0).margin(1e-4));
    CHECK(exportedBounds.getMin().y == Catch::Approx(0.0).margin(1e-4));
    CHECK(exportedBounds.getMin().z == Catch::Approx(0.0).margin(1e-4));
    CHECK(exportedBounds.getMax().x == Catch::Approx(2.0).margin(1e-4));
}
#endif
