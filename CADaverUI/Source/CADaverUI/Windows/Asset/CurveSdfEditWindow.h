#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Component/AssetComboBox.h"
#include "Windows/Window.h"

#include <cstddef>
#include <string>
#include <vector>

class CurveSdfEditWindow final : public Window
{
  public:
    CurveSdfEditWindow();
    virtual ~CurveSdfEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTargetAsset(const CADacomb::GUID& assetGuid);

  private:
    void loadFromAsset();
    void applyUpdate();

    AssetComboBox     assetComboBox;
    CADacomb::GUID    loadedAssetGuid;
    bool              hasLoaded        = false;
    int               samplesPerCurve  = 8;
    float             smoothBlend      = 0.0f;
    float             padding          = 0.5f;
    float             smoothness       = 0.0f;
    size_t            linkedCurveCount = 0;
    std::vector<char> helperBuffer;
    std::vector<char> expressionBuffer;
    std::string       errorMessage;
};
