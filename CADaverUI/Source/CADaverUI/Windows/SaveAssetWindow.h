#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Component/AssetComboBox.h"
#include "Windows/Window.h"

#include <string>

// Dialog window for exporting a project asset to disk.
class SaveAssetWindow final : public Window
{
  public:
    SaveAssetWindow();
    virtual ~SaveAssetWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    void setTargetAsset(const CADacomb::GUID& assetGuid);
    void setContextRegion(const CADacomb::GUID& newContextRegionGuid);

  private:
    void        browseFile();
    void        executeSave();
    std::string getDefaultExtension(const std::string& assetType) const;

    AssetComboBox  assetComboBox;
    CADacomb::GUID contextRegionGuid;
    std::string    filePath;
    bool           browseOnOpen = true;
};
