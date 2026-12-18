#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <cstdint>
#include <string>
#include <vector>

// Specialized AssetCard for TextureResource assets.
class TextureResourceAssetCard : public AssetCard
{
  public:
    TextureResourceAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~TextureResourceAssetCard();

    void renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    bool                 hasCache       = false;
    bool                 hasTexture     = false;
    size_t               cachedRevision = 0;
    uint32_t             textureWidth   = 0;
    uint32_t             textureHeight  = 0;
    uint32_t             previewWidth   = 0;
    uint32_t             previewHeight  = 0;
    std::vector<uint8_t> previewPixels;
};
