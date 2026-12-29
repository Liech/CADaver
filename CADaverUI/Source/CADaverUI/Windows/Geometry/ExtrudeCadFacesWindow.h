#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <set>
#include <string>

// Dialog window for extruding selected B-Rep faces of a CadAsset along their outward normals.
class ExtrudeCadFacesWindow final : public Window
{
  public:
    ExtrudeCadFacesWindow();
    virtual ~ExtrudeCadFacesWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    void setTarget(const CADacomb::GUID& assetGuid, const std::set<size_t>& faceIndices);

  private:
    void executeExtrusion();

    CADacomb::GUID   targetAssetGuid;
    std::set<size_t> targetFaceIndices;
    double           distance = 1.0;
    std::string      errorMessage;
};
