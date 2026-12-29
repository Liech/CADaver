#pragma once

#include "Windows/Window.h"

#include <string>
#include <utility>
#include <vector>

// UI window presenting all registered asset classes and their descriptions.
class AssetsInfoWindow final : public Window
{
  public:
    AssetsInfoWindow();
    virtual ~AssetsInfoWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    void selectAsset(const std::string& assetType);

  private:
    void loadData();

    std::vector<std::pair<std::string, std::string>> entries;
    int                                              selectedIndex     = 0;
    bool                                             loaded            = false;
    bool                                             scrollToSelection = false;
};