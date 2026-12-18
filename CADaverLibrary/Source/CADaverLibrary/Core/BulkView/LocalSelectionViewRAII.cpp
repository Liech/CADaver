#include "Core/BulkView/LocalSelectionViewRAII.h"

LocalSelectionViewRAII::LocalSelectionViewRAII(const CADacomb::GUID& assetGuidInput, const SelectionEntry& entryInput)
  : SelectionViewRAII(assetGuidInput)
  , entry(std::cref(entryInput))
{
}

LocalSelectionViewRAII::~LocalSelectionViewRAII() {}

const SelectionEntry& LocalSelectionViewRAII::get() const
{
    return entry.get();
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("SelectionViewRAII/TracksLifetimeAndReturnsNullForUnselected")
{
    GatedDatabase gatedDatabase;
    CHECK_FALSE(SelectionViewRAII::isInUse());
    CHECK(gatedDatabase.getSelectionView(CADacomb::GUID::random()) == nullptr);
    CHECK_FALSE(SelectionViewRAII::isInUse());

    Polyglot::Node cubeRes = gatedDatabase.execute({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetName",      "BoxPart" }
    });
    REQUIRE(cubeRes["type"].asString() == "GenerateCube");
    CADacomb::GUID cubeId(cubeRes["assetGuid"].asString());

    REQUIRE(gatedDatabase
              .execute({
                {       "type",     "SelectAsset" },
                {    "version",                 1 },
                {  "assetGuid", cubeId.toString() },
                {       "mode",         "Replace" },
                { "subObjects",           nullptr }
    })["type"]
              .asString() == "SelectAsset");

    {
        std::unique_ptr<SelectionViewRAII> view = gatedDatabase.getSelectionView(cubeId);
        REQUIRE(view != nullptr);
        CHECK(SelectionViewRAII::isInUse());
        CHECK(view->get().getTargetGuid() == cubeId);
    }

    CHECK_FALSE(SelectionViewRAII::isInUse());
}
#endif
