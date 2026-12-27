#include "Core/Execution/LockedAssetMetadata.h"

LockedAssetMetadata::LockedAssetMetadata() {}

LockedAssetMetadata::LockedAssetMetadata(const CADacomb::GUID& idInput, const std::string& nameInput, const std::string& typeInput, bool visibleInput, float progressInput)
  : id(idInput)
  , name(nameInput)
  , type(typeInput)
  , visible(visibleInput)
  , progress(progressInput)
{
}

LockedAssetMetadata::~LockedAssetMetadata() {}

const CADacomb::GUID& LockedAssetMetadata::getId() const
{
    return id;
}

void LockedAssetMetadata::setId(const CADacomb::GUID& newId)
{
    id = newId;
}

const std::string& LockedAssetMetadata::getName() const
{
    return name;
}

void LockedAssetMetadata::setName(const std::string& newName)
{
    name = newName;
}

const std::string& LockedAssetMetadata::getType() const
{
    return type;
}

void LockedAssetMetadata::setType(const std::string& newType)
{
    type = newType;
}

bool LockedAssetMetadata::isVisible() const
{
    return visible;
}

void LockedAssetMetadata::setVisible(bool newVisible)
{
    visible = newVisible;
}

float LockedAssetMetadata::getProgress() const
{
    return progress;
}

void LockedAssetMetadata::setProgress(float newProgress)
{
    progress = newProgress;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("LockedAssetMetadata/GettersAndSetters")
{
    CADacomb::GUID      id = CADacomb::GUID::random();
    LockedAssetMetadata meta(id, "Voxel8K", "Voxel1Bit", true, 0.25f);

    CHECK(meta.getId() == id);
    CHECK(meta.getName() == "Voxel8K");
    CHECK(meta.getType() == "Voxel1Bit");
    CHECK(meta.isVisible());
    CHECK(meta.getProgress() == 0.25f);

    CADacomb::GUID newId = CADacomb::GUID::random();
    meta.setId(newId);
    meta.setName("Updated");
    meta.setType("Triangulation");
    meta.setVisible(false);
    meta.setProgress(0.75f);

    CHECK(meta.getId() == newId);
    CHECK(meta.getName() == "Updated");
    CHECK(meta.getType() == "Triangulation");
    CHECK_FALSE(meta.isVisible());
    CHECK(meta.getProgress() == 0.75f);
}
#endif
