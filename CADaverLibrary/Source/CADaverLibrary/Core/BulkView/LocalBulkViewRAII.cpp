#include "Core/BulkView/LocalBulkViewRAII.h"

#include <cassert>
#include <utility>

LocalBulkViewRAII::LocalBulkViewRAII(const CADacomb::GUID& assetGuidInput, std::shared_ptr<const Asset> assetInput)
  : BulkViewRAII(assetGuidInput)
  , asset(std::move(assetInput))
{
    assert(asset != nullptr);
}

LocalBulkViewRAII::~LocalBulkViewRAII() {}

const Asset& LocalBulkViewRAII::get() const
{
    return *asset;
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"
#include "Geometry/Triangulation/TriangulationAsset.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("BulkViewRAII/TracksLifetimeAndReturnsNullForMissing")
{
    GatedDatabase gatedDatabase;
    CHECK_FALSE(BulkViewRAII::isInUse());
    CHECK(gatedDatabase.getBulkView(CADacomb::GUID::random()) == nullptr);
    CHECK_FALSE(BulkViewRAII::isInUse());

    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",      "BoxPart" }
    });
    REQUIRE(cubeRes["type"].asString() == "GenerateCube");
    CADacomb::GUID cubeId(cubeRes["assetGuid"].asString());

    {
        std::unique_ptr<BulkViewRAII> view = gatedDatabase.getBulkView(cubeId);
        REQUIRE(view != nullptr);
        CHECK(BulkViewRAII::isInUse());
        CHECK(view->isType<TriangulationAsset>());
        CHECK(view->get<TriangulationAsset>().getId() == cubeId);
    }

    CHECK_FALSE(BulkViewRAII::isInUse());
}
#endif
