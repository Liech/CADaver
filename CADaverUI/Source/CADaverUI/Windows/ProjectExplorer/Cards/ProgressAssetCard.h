#pragma once

#include "Windows/ProjectExplorer/Cards/AssetCard.h"

#include <chrono>

// Specialized AssetCard rendering an in-progress task progress bar and task context menu.
class ProgressAssetCard : public AssetCard
{
  public:
    ProgressAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot);
    virtual ~ProgressAssetCard();

    bool renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const override;
    bool canHide() const override;

  protected:
    void        onDoubleClick(GatedDatabase& gatedDatabase, Windows& windows) const override;
    std::string getIcon() const override;
    void        renderCustomBody() override;

  private:
    float                                 cachedProgress = 0.0f;
    bool                                  hasPolled      = false;
    std::chrono::steady_clock::time_point lastPollTime;
};
