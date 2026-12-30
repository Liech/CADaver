#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Geometry/SDF/Sdf.h"
#include "Component/AssetComboBox.h"
#include "Windows/Window.h"

#include <string>
#include <vector>

// Live inspector and editor window for modifying an SdfResource's formula and CSG smoothness.
class SdfEditWindow final : public Window
{
  public:
    SdfEditWindow();
    virtual ~SdfEditWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    void setTargetAsset(const CADacomb::GUID& assetGuid);
    void setContextRegion(const CADacomb::GUID& newContextRegionGuid);

  private:
    void loadFromAsset();
    void applyUpdate();
    void syncBuffersFromSdf();
    void syncSdfFromBuffers();

    AssetComboBox     assetComboBox;
    CADacomb::GUID    contextRegionGuid;
    CADacomb::GUID    loadedAssetGuid;
    CADacomb::Sdf     sdf;
    std::vector<char> helperBuffer;
    std::vector<char> expressionBuffer;
    float             smoothness = 0.0f;
    std::string       errorMessage;
    bool              hasLoaded = false;
};
